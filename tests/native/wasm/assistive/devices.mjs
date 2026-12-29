// [Documentation](../../../../docs/pascal/program-structure/compiler/web-assistive.md)

import {execFileSync,spawn} from 'node:child_process';
import {chmodSync,existsSync,mkdirSync,readFileSync,statSync,writeFileSync} from 'node:fs';
import {connect,createServer} from 'node:net';
import {createInterface} from 'node:readline';
import {setTimeout as delay} from 'node:timers/promises';
import assert from 'node:assert/strict';

function start(program,args) {
  const child = spawn(program,args,{stdio:['ignore','ignore','inherit']});
  child.unref();
  return child;
}

async function until(test,message) {
  const end = performance.now() + 7000;
  while (!test()) {
    if (performance.now() > end) throw Error(message());
    await delay(25);
  }
}

// Read the speech protocol between Orca and Speech Dispatcher. Keep only
// text sent to the synthesizer, excluding voice settings and service replies.
function speech(client,lines) {
  const engine = connect('/tmp/run/engine.sock');
  engine.on('error',() => client.destroy());
  client.on('error',() => engine.destroy());
  client.pipe(engine).pipe(client);
  engine.unref();
  let speaking = false;
  createInterface({input:client}).on('line',line => {
    if (!speaking) {
      if (/^SPEAK$/i.test(line)) speaking = true;
      else if (/^CHAR /i.test(line)) lines.push(line.slice(5));
    } else if (line === '.') speaking = false;
    else lines.push(line.replace(/<[^>]*>/g,'').trim());
  });
}

// Observe both the rendered text and the dot patterns sent by the virtual
// BRLTTY driver. A cursor blink can change the dots without a new text line.
function braille(client,frames,width) {
  let text = '';
  createInterface({input:client}).on('line',line => {
    if (line.startsWith('Visual "')) text = line.slice(8,-1).trimEnd();
    if (line.startsWith('Braille "')) {
      const cells = line.slice(9,-1).split('|').map(dots => dots.trim());
      frames.push({text,cells});
    }
  });
  client.write('cells '+width+'\n');
}

async function listen(path,accept) {
  const server = createServer(client => {
    client.unref();
    accept(client);
  });
  await new Promise((resolve,reject) => server.once('error',reject).listen(path,resolve));
  server.unref();
}

// Start the reader and both output devices in the private test namespace.
// Return a cursor over the two independent output streams for each action.
export async function devices(width) {
  assert.equal(process.env.HOME,'/tmp/home');
  assert.equal(process.env.SPEECHD_ADDRESS,'unix_socket:/tmp/run/speech.sock');
  chmodSync('/tmp/run',0o700);
  mkdirSync('speech/modules',{recursive:true});
  writeFileSync('speech/modules/espeak-ng.conf','');
  writeFileSync('speech/speechd.conf',[
    'AddModule "espeak-ng" "sd_espeak-ng" "espeak-ng.conf"','DefaultModule espeak-ng',
    'AudioOutputMethod "alsa"','AudioALSADevice "capture"','DisableAutoSpawn'
  ].join('\n')+'\n');
  writeFileSync('alsa.conf','</usr/share/alsa/alsa.conf>\n'+
    'pcm.capture { type file slave.pcm "null" file "/tmp/test.raw" format "raw" }\n');
  const spoken = [], display = [];
  let displaySocket;
  await listen('/tmp/run/cells.sock',client => {
    displaySocket = client;
    braille(client,display,width);
  });
  await listen('/tmp/run/speech.sock',client => speech(client,spoken));
  start('openbox',[]);
  const dispatcher = start('speech-dispatcher',['-s','-t','0','-C','/tmp/speech','-L','/tmp','-S','/tmp/run/engine.sock']);
  const driver = start('brltty',['-n','-q','-f','/dev/null','-b','vr','-d','client:/tmp/run/cells.sock','-x','no',
    '-s','no','-A','host=:0,auth=user','-t','en-nabcc','-W','/tmp','-U','/tmp']);
  await until(() => existsSync('/tmp/run/engine.sock') && existsSync('/var/lib/BrlAPI/0') && display.length,
    () => 'Speech Dispatcher or the virtual braille display did not start');
  const set = (schema,key,value) => execFileSync('gsettings',['set',schema,key,value]);
  set('org.gnome.desktop.interface','toolkit-accessibility','true');
  set('org.gnome.desktop.a11y.applications','screen-reader-enabled','true');
  // Do not race a page-wide reading pass against the keyboard focus under test.
  set('org.gnome.Orca.Document:/org/gnome/orca/default/document/','say-all-on-load','false');
  const reader = start('orca',[]);
  await until(() => spoken.length && display.some(f => f.text.includes('Screen reader on')),
    () => 'Missing Orca startup output: '+JSON.stringify([spoken,display.map(f => f.text)]));
  return {
    mark() { return {voice:spoken.length,line:display.length}; },
    async stop() {
      for (const child of [reader,driver,dispatcher]) {
        if (child.exitCode !== null || child.signalCode !== null) continue;
        child.kill('SIGTERM');
        await until(() => child.exitCode !== null || child.signalCode !== null,
          () => child.spawnfile+' did not exit');
      }
    },
    async expect({voice,line},words,text,pan = false) {
      const heard = () => spoken.slice(voice).join(' ');
      const find = () => display.slice(line).find(frame => frame.text.includes(text));
      const verify = frame => {
        assert.equal(frame.cells.length,width);
        assert(frame.cells.some(Boolean));
      };
      const failure = () => JSON.stringify({words,text,speech:heard(),braille:display.slice(line).map(f => f.text)});
      await until(() => words.every(word => heard().includes(word)),failure);
      // A verbose reader can prefix a row with many cells of context.
      // Orca repeats a partly visible word when the display pans right.
      let frame;
      if (pan) {
        await until(() => display.length > line,failure);
        await delay(150);
        let row = display.at(-1).text;
        for (let i=0;i<Math.ceil(256/width) && !find();i++) {
          const last = display.at(-1);
          verify(last);
          displaySocket.write('FWinRt\n');
          await until(() => display.at(-1).text !== last.text,failure);
          const next = display.at(-1);
          let overlap = Math.min(row.length,next.text.length);
          while (overlap && !row.endsWith(next.text.slice(0,overlap))) overlap--;
          row += (overlap ? '' : ' ') + next.text.slice(overlap);
          if (row.includes(text)) {
            frame = next;
            break;
          }
        }
      }
      if (!frame) {
        await until(find,failure);
        frame = find();
      }
      verify(frame);
      // Let the reader finish secondary output such as the column number.
      let count, changed;
      await until(() => {
        if (count !== spoken.length + display.length) {
          count = spoken.length + display.length;
          changed = performance.now();
        }
        return performance.now() - changed >= 120;
      },() => 'Continuous reader output');
      return frame;
    },
    once({voice},text) {
      const speech = spoken.slice(voice).join(' ');
      assert.equal(speech.split(text).length,2,'Expected one announcement of '+text);
    },
    exclude({voice,line},value,keys = false) {
      const contains = text => text.replace(/\s/g,'').includes(value);
      const messages = spoken.slice(voice);
      assert(!contains(messages.join('')),'Private text reached speech');
      const frames = display.slice(line);
      if (keys) {
        const echo = text => text.split(/\s+/).some(word => word.length === 1 && value.includes(word.toLowerCase()));
        assert(!messages.some(echo),'An individual private key reached speech');
        assert(!frames.some(frame => echo(frame.text)),'An individual private key reached braille');
      }
      assert(!frames.some(f => contains(f.text)),'Private text reached braille');
    },
    audioOffset() {
      const path = '/tmp/test.raw';
      return existsSync(path) ? statSync(path).size : 0;
    },
    audioBytes(offset) {
      const samples = readFileSync('/tmp/test.raw').subarray(offset);
      assert(samples.some(byte => byte !== 0),'Silent synthesis');
      return samples.length;
    }
  };
}
