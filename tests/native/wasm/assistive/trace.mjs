// [Documentation](../../../../docs/pascal/program-structure/compiler/web-assistive.md)

import assert from 'node:assert/strict';
import {execFileSync} from 'node:child_process';
import {chromium,firefox} from 'playwright';
import {testServer} from '../server.mjs';
import {devices} from './devices.mjs';
import {files} from './files.mjs';

// Input must pass through the X server, Orca and the browser. Playwright
// mounts each fixture and checks the committed model after keyboard input.
function key(name) {
  execFileSync('xdotool',['key',name]);
}

async function exercise(type,port,output) {
  const browser = await type.launch({headless:false,...(type === chromium ?
    {args:['--force-renderer-accessibility']} : {firefoxUserPrefs:{'accessibility.force_disabled':-1}})});
  const page = await browser.newPage({viewport:{width:720,height:900}});
  page.setDefaultTimeout(7500);
  const errors = [];
  page.on('pageerror',error => errors.push(error.message));
  try {
    const offset = output.audioOffset();
    const ready = output.mark();
    await page.goto('http://127.0.0.1:'+port+'/');
    await page.bringToFront();
    await output.expect(ready,['Finished loading'],'Finished loading');
    async function mount(name) {
      await page.evaluate(async name => {
        window.app?.close();
        const {mount} = await import('./host.mjs');
        window.app = await mount(document.querySelector('canvas'),name+'.wasm',{browse:true,fileAccess:true});
        await new Promise(resolve => requestAnimationFrame(resolve));
        document.querySelector('textarea').focus();
      },name);
      await page.waitForFunction(() => document.hasFocus() && app.frames > 0);
    }
    const root = page.locator('textarea + div');
    const activate = (role,name) => root.getByRole(role,{name,exact:true}).evaluate(node => node.click());
    const focus = name => page.waitForSelector('textarea[aria-label="'+name+'"]',{state:'attached'});
    async function hear(action,words,text,pan = false) {
      const cursor = output.mark();
      await action();
      return output.expect(cursor,words,text,pan);
    }
    async function notice(action,text) {
      const cursor = output.mark();
      await action();
      await output.expect(cursor,[text],text);
      output.once(cursor,text);
    }
    const start = output.mark();
    await mount('specialized');
    await output.expect(start,['Application input'],'Application input');
    await hear(() => activate('slider','Gain'),['Gain','slider','2 dB'],'Gain 2 dB');
    const gain = await hear(() => key('Right'),['3 dB'],'Gain 3 dB');
    // North American Braille Computer Code. The cursor adds dots 7 and 8.
    const cells = gain.cells.slice(gain.text.indexOf('Gain'),gain.text.indexOf('Gain')+9);
    assert.equal(cells[0].replace(/[78]/g,''),'1245');
    assert.deepEqual(cells.slice(1),['1','24','1345','','25','','145','127']);
    await hear(() => key('Tab'),['Pan','slider'],'Pan 0');
    await hear(() => key('End'),['5'],'Pan 5');
    await hear(() => key('shift+Tab'),['Gain','3 dB'],'Gain 3 dB');
    await focus('Gain');

    await mount('editors');
    await hear(() => activate('treegrid','people'),['Name'],'Name');
    await focus('people');
    await hear(() => key('Down'),['row 2','Tom'],'row 2, Tom',true);
    await hear(() => key('Up'),['row 1','Ada'],'row 1, Ada',true);
    await hear(() => key('Right'),['City','Bonn'],'Edit City, row 1, Bonn',true);
    await hear(() => key('Left'),['Name','Ada'],'Edit Name, row 1, Ada',true);
    const privateEdit = output.mark();
    await hear(() => key('Return'),['Name, row 1','entry'],'Name, row 1');
    await page.keyboard.insertText('DraftMarker');
    await hear(() => key('Escape'),['Name'],'Name');
    await focus('people');
    await hear(() => key('Right'),['City','Bonn'],'Edit City, row 1, Bonn',true);
    output.exclude(privateEdit,'DraftMarker');
    await page.getByText('Commits 0 Ada Bonn Tom Kiel',{exact:true}).waitFor({state:'attached'});

    await mount('formfields');
    const code = root.locator('input[type=password][aria-label=Verification]');
    await hear(() => code.evaluate(node => node.focus()),['Verification','password'],'Verification');
    assert(await code.evaluate(node => node === document.activeElement));
    // Use digits distinct from the "6 digits" and "24 px" descriptions.
    const digits = '583791';
    const privateCode = output.mark();
    execFileSync('xdotool',['type','--delay','105',digits]);
    await page.getByText('Digits 6',{exact:true}).waitFor({state:'attached'});
    await hear(() => key('Tab'),['Width','24 px'],'Width 24 px');
    output.exclude(privateCode,digits,true);
    await hear(() => activate('tab','Choices'),['Choices'],'Choices',true);
    const masked = root.locator('input[type=password][aria-label=Passphrase]');
    await hear(() => activate('slider','Count'),['Count'],'Count',true);
    await focus('Count');
    await hear(() => key('Tab'),['Passphrase','password'],'Passphrase',true);
    assert(await masked.evaluate(node => node === document.activeElement));
    const privateText = output.mark();
    execFileSync('xdotool',['type','--delay','105','quartz']);
    await page.getByText('Masked 6',{exact:true}).waitFor({state:'attached'});
    await hear(() => key('shift+Tab'),['Count'],'Count',true);
    output.exclude(privateText,'quartz',true);
    await files(page,{mount,activate,focus,hear,notice,key});
    await page.evaluate(() => app.close());
    assert.deepEqual(errors,[]);
    console.log(type.name(),browser.version(),'Orca speech, '+width+'-cell braille and privacy passed',output.audioBytes(offset),'PCM bytes');
  } finally { await browser.close(); }
}

const width = Number(process.argv[2]);
const output = await devices(width);
const server = testServer(['specialized.wasm','editors.wasm','formfields.wasm','filesystem.wasm']);
await new Promise(resolve => server.listen(0,'127.0.0.1',resolve));
try {
  for (const type of [chromium,firefox]) await exercise(type,server.address().port,output);
} finally { server.close(); await output.stop(); }
