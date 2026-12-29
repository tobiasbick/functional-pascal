// [Documentation](../../../docs/pascal/program-structure/compiler/web.md)

import {interactions} from './interaction.mjs';
import {navigation} from './navigation.mjs';
import {cases,runCases} from './cases/index.mjs';
import {compare,digest} from './cases/pixels.mjs';
import {chromium, firefox} from 'playwright';
import {testServer} from './server.mjs';
import assert from 'node:assert/strict';

// SHA-256 over RGBA8 before input and after the theme change. No channel tolerance.
const initial = [
  '068cf975322735976bf67c11de89169157f0f4d71f09ab5d1b0c5abcbc03b59a',
  'd85f9679ac93a614563df3469fd0e624ec6f545385bc69265dc89f55abdd4aa1'
];
const edited = [
  '4cb3bb488e33649dd3f006a11d1b643572106c1d44195217e8ca5e6d0422c48f',
  '1c4f691420134d005cd2e38d3278052efff6d96f769da8aeb562bef575f9ef49'
];

const baseline = process.argv.includes('--baseline');
const server = testServer([
  'probe.mjs',
  'collections.wasm', ...Object.keys(cases).map(name => name+'.wasm'),
  'graphics.mjs', 'profiles.mjs', 'vectors-scalar.wasm', 'vectors-simd128.wasm',
  ...(baseline ? ['scan-scalar.wasm', 'scan-old.wasm', 'scan-simd128.wasm'] : []),
  'short-scalar.wasm', 'short-simd128.wasm',
  'interaction.wasm', 'caller.wasm', 'browser.wasm', 'jobs.wasm', 'sample.wasm'
]);

async function boundary() {
  const {probe, fpProbe, rejectJob, deliveries} = await import('./probe.mjs');
  const [core, caller, program, jobs, sample] = await Promise.all(
    ['cui-wasm32', 'caller', 'browser', 'jobs', 'sample'].map(name =>
      WebAssembly.compileStreaming(fetch(name + '.wasm'))));
  for (const module of [core, caller, program, jobs, sample]) {
    for (const item of WebAssembly.Module.imports(module)) {
      if (/wasi|cui_app_/.test(item.module + '.' + item.name)) throw Error(item.name);
    }
  }
  await deliveries();
  await rejectJob(core, jobs);
  return [probe(core, caller), await fpProbe(core, program)];
}

async function trace(browser, scale, reference) {
  const renderer = reference ? 'webgl2' : 'software';
  const page = await browser.newPage({viewport:{width:520, height:320}, deviceScaleFactor:scale, reducedMotion:'reduce'});
  const errors = [];
  page.on('pageerror', e => errors.push(e.message));
  page.setDefaultTimeout(10000);
  await page.goto('http://127.0.0.1:' + server.address().port + '/');
  if (!reference && scale === 1) assert.deepEqual(await page.evaluate(boundary), [153600, 153600]);
  await page.evaluate(async renderer => {
    const getContext = HTMLCanvasElement.prototype.getContext;
    HTMLCanvasElement.prototype.getContext = function(type, ...args) {
      const ctx = getContext.call(this, type, ...args);
      if (type === 'webgl2') window.gpu = ctx;
      return ctx;
    };
    const {mount} = await import('./host.mjs');
    const clipboard = {
      async readText() {
        if (!window.hold) { window.denied = true; throw Error('denied'); }
        return new Promise(resolve => window.reply = resolve);
      },
      async writeText() {}
    };
    window.app = await mount(document.querySelector('canvas'), 'sample.wasm', {renderer, clipboard, label:(kind,key) => kind === 'input' && key === 'name' ? 'Your name' : '', clock:() => 1000 + (window.scrolling ? performance.now() : 0)});
  }, renderer);
  const settle = () => page.waitForFunction(() => app.frames >= 2 && app.idle && !app.closed);
  await settle();
  const idle = await page.evaluate(() => app.frames);
  await page.waitForTimeout(100);
  assert.equal(await page.evaluate(() => app.frames), idle);
  assert.equal(await page.evaluate(() => app.renderer), renderer);
  const light = await compare(page, reference?.light, initial[scale - 1]);

  async function click(x,y) {
    await page.mouse.move(x,y);
    await page.mouse.down();
    const previous = await page.evaluate(() => app.frames);
    await page.evaluate(() => window.dispatchEvent(new Event('resize')));
    await page.waitForFunction(n => app.frames > n,previous);
    await page.mouse.up();
  }
  await click(100, 116);
  const flush = () => page.evaluate(() => new Promise(resolve =>
    requestAnimationFrame(() => requestAnimationFrame(() => resolve()))));
  await flush();
  assert.equal(await page.locator('textarea').getAttribute('aria-label'),'Your name');
  await page.keyboard.type('Abc');
  await page.evaluate(() => {
    const edit = document.querySelector('textarea');
    for (const name of ['compositionstart', 'compositionupdate', 'compositionend'])
      edit.dispatchEvent(new CompositionEvent(name, {data:'ö'}));
  });
  await flush();
  await page.keyboard.press('Control+v');
  await page.waitForFunction(() => window.denied);
  await page.evaluate(() => window.hold = true);
  await page.keyboard.press('Control+v');
  await page.waitForFunction(() => !!window.reply);
  await page.keyboard.press('Tab');
  await page.evaluate(() => window.reply('stale'));
  await flush();
  assert.equal(await page.locator('textarea').getAttribute('aria-label'),'Add observation');
  await click(85, 211);
  await settle();
  await click(200, 211);
  await settle();
  await page.mouse.move(512, 315);
  await settle();
  assert.equal(await page.evaluate(() => app.renderer), renderer);
  const dark = await compare(page, reference?.dark, edited[scale - 1]);
  if (reference && scale === 1) {
    await page.evaluate(() => gpu.getExtension('WEBGL_lose_context').loseContext());
    await page.waitForFunction(() => app.renderer === 'software');
    await settle();
    assert.equal(await page.evaluate(digest), edited[scale - 1]);
  }

  await page.setViewportSize({width:540, height:180});
  await page.mouse.move(110, 110);
  await page.waitForFunction(h => document.querySelector('canvas').height === h, 180 * scale);
  await settle();
  const top = await page.evaluate(digest);
  const frames = await page.evaluate(() => app.frames);
  await page.evaluate(() => window.scrolling = true);
  await page.mouse.wheel(0, 180);
  await page.waitForFunction(n => app.frames > n, frames);
  await settle();
  assert.notEqual(await page.evaluate(digest), top);
  let clicked;
  if (scale === 2) {
    await page.setViewportSize({width:520, height:320});
    await page.waitForFunction(() => document.querySelector('canvas').height === 640);
    await settle();
    await page.mouse.move(85, 211);
    await settle();
    const before = await page.evaluate(digest);
    if (reference) {
      // Lose the context inside the first draw after input. The host must commit only once.
      await page.evaluate(() => {
        const ext = gpu.getExtension('WEBGL_lose_context');
        gpu.drawElements = () => ext.loseContext();
      });
    }
    await page.mouse.down();
    await page.mouse.up();
    if (reference) await page.waitForFunction(() => app.renderer === 'software');
    await settle();
    clicked = await page.evaluate(digest);
    assert.notEqual(clicked, before);
    if (reference) assert.equal(clicked, reference.clicked);
  }
  await page.evaluate(() => {
    window.dispatchEvent(new Event('resize'));
    app.close();
    app.close();
  });
  assert(await page.evaluate(() => app.closed && app.idle && !document.querySelector('textarea')));
  if (reference && scale === 1) {
    await page.evaluate(async () => {
      const {mount} = await import('./host.mjs');
      const original = HTMLCanvasElement.prototype.getContext;
      HTMLCanvasElement.prototype.getContext = function(name, ...args) {
        return name === 'webgl2' ? null : original.call(this,name,...args);
      };
      window.app = await mount(document.querySelector('canvas'), 'sample.wasm', {renderer:'webgl2'});
    });
    await settle();
    assert.equal(await page.evaluate(() => app.renderer), 'software');
    await page.evaluate(() => app.close());
  }
  assert.deepEqual(errors, []);
  await page.close();
  return {light, dark, clicked};
}

// Exercise the progress views at both pixel scales while the job is live.
async function widgets(browser,scale,renderer) {
  const page = await browser.newPage({viewport:{width:520,height:320},deviceScaleFactor:scale});
  try {
    await page.goto('http://127.0.0.1:' + server.address().port + '/');
    await page.evaluate(async renderer => {
      const {mount} = await import('./host.mjs');
      window.failure = '';
      window.keys = new Set();
      window.session = await mount(document.querySelector('canvas'),'jobs.wasm',{
        renderer, onError:e => window.failure = e.message,
        label(kind,key) { keys.add(key); }
      });
    },renderer);
    await page.waitForFunction(() => session.frames > 0 || session.closed);
    await page.mouse.move(160,280);
    await page.mouse.wheel(0,320);
    await page.waitForFunction(() => session.closed || keys.has('panels'));
    assert.deepEqual(await page.evaluate(() => [failure,session.renderer,
      ['save','files','notes','editors','actions','details-ready','overlays','panels'].filter(key => !keys.has(key)),
      document.querySelector('canvas').width]),['',renderer,[],520*scale]);
    await page.evaluate(() => session.close());
    assert.equal(await page.evaluate(() => session.workers),0);
  } finally { await page.close(); }
}

// Hold real packets in transit until restart, cancellation and renderer fallback finish.
async function interrupt(page) {
  await page.setViewportSize({width:520,height:320});
  await page.evaluate(async () => {
    const {mount} = await import('./host.mjs');
    const canvas = document.querySelector('canvas');
    const get = HTMLCanvasElement.prototype.getContext;
    HTMLCanvasElement.prototype.getContext = function(name,...args) {
      const result = get.call(this,name,...args);
      if (name === 'webgl2') window.gpu = result;
      return result;
    };
    window.sent = [];
    window.files = [];
    window.fileErrors = [];
    window.session = await mount(canvas,'jobs.wasm',{
      browse:true, onFiles:items => files.push(items.map(f => f.name)),
      onFileError:e => fileErrors.push(e.name),
      renderer:'webgl2', onError:e => window.failure = e.message,
      createWorker(url) {
        const worker = new Worker(url,{type:'module'});
        const relay = {
          postMessage(data,transfer) {
            if (data.program) {
              relay.kind = data.kind;
              sent.push(relay);
            }
            worker.postMessage(data,transfer);
          },
          terminate() { relay.stopped = true; worker.terminate(); }
        };
        worker.onmessage = event => relay.release = () => relay.onmessage(event);
        worker.onerror = event => relay.onerror(event);
        return relay;
      }
    });
    HTMLCanvasElement.prototype.getContext = get;
  });
  const settle = () => page.waitForFunction(() => session.idle && !session.closed);
  await page.waitForFunction(() => sent.length === 2 && sent.every(job => job.release));
  await settle();
  assert.equal(await page.evaluate(() => session.renderer),'webgl2');
  const times = [];
  async function press(y) {
    await page.mouse.move(60,y);
    await settle();
    const before = await page.evaluate(() => [session.frames,performance.now()]);
    await page.mouse.down();
    await page.waitForFunction(n => session.frames > n,before[0]);
    times.push(await page.evaluate(t => performance.now()-t,before[1]));
    await page.mouse.up();
    await settle();
  }
  await press(116);
  await page.waitForFunction(() => sent.length >= 3 && sent.at(-1).release);
  assert(await page.evaluate(() => sent.find(job => job.kind === 'command').stopped));
  await page.evaluate(() => {
    sent.find(job => job.kind === 'command').release();
    gpu.getExtension('WEBGL_lose_context').loseContext();
  });
  await page.waitForFunction(() => session.renderer === 'software');
  await page.evaluate(() => {
    const canvas = document.querySelector('canvas');
    const dataTransfer = new DataTransfer();
    for (const name of ['Grüße.txt','skip.png','two.txt'])
      dataTransfer.items.add(new File(['test'],name));
    for (const type of ['dragenter','dragover','drop']) {
      const event = new DragEvent(type,{dataTransfer,clientX:60,clientY:215,cancelable:true});
      if (canvas.dispatchEvent(event)) throw Error('Unhandled file drag');
    }
  });
  await page.waitForFunction(() => session.workers === 1 || session.closed);
  assert.deepEqual(await page.evaluate(() => [failure,files,fileErrors]),['',[['Grüße.txt','skip.png','two.txt']],[]]);
  const chooser = page.waitForEvent('filechooser');
  await page.mouse.click(60,215,{delay:80});
  const picker = await chooser;
  assert.equal(await picker.element().getAttribute('accept'),'.txt');
  await picker.setFiles({name:'start.txt',mimeType:'text/plain',buffer:Buffer.from('test')});
  await page.waitForFunction(() => session.workers === 2 || session.closed);
  assert.deepEqual(await page.evaluate(() => [failure,files.at(-1),fileErrors]),['',['start.txt'],[]]);
  // Two drops in the same event batch must trigger two model transitions.
  const previous = await page.evaluate(() => {
    const count = sent.length;
    for (let i=0;i<2;i++) {
      const dataTransfer = new DataTransfer();
      dataTransfer.items.add(new File(['test'],'start.txt'));
      document.querySelector('canvas').dispatchEvent(new DragEvent('drop',
        {dataTransfer,clientX:60,clientY:215,cancelable:true}));
    }
    return count;
  });
  await page.waitForFunction(count => sent.length >= count + 2 || session.closed,previous);
  assert.deepEqual(await page.evaluate(() => [failure,sent.length,session.workers]),['',previous+2,2]);
  await page.evaluate(async () => {
    const deny = () => { throw new DOMException('Denied','NotAllowedError'); };
    const show = HTMLInputElement.prototype.showPicker;
    const canvas = document.querySelector('canvas');
    canvas.requestFullscreen = HTMLInputElement.prototype.showPicker = deny;
    try {
      for (const action of [() => session.openFiles(60,215), () => session.fullscreen()]) {
        try { await action(); throw Error('Expected denial'); }
        catch (e) { if (e.name !== 'NotAllowedError') throw e; }
      }
    } finally {
      HTMLInputElement.prototype.showPicker = show;
      delete canvas.requestFullscreen;
    }
  });
  await press(160);
  await page.waitForFunction(() => session.workers === 1);
  await press(116);
  await page.waitForFunction(() => session.workers === 2 && sent.at(-1).release);
  await page.evaluate(() => {
    const show = HTMLInputElement.prototype.showPicker;
    HTMLInputElement.prototype.showPicker = () => {};
    window.pending = session.openFiles(60,215);
    HTMLInputElement.prototype.showPicker = show;
    sent.at(-1).release();
    session.close();
    for (const job of sent) job.release?.();
  });
  assert(await page.evaluate(() => sent.every(job => job.stopped) && !session.workers &&
    !failure && session.idle && session.closed && !document.querySelector('textarea')));
  assert.deepEqual(await page.evaluate(async () => [await pending,!!document.querySelector('input'),session.memoryBytes]),[[],false,0]);
  console.log('Worker input round trip (ms)',times);
  await page.evaluate(async () => {
    const {mount} = await import('./host.mjs');
    const canvas = document.querySelector('canvas');
    try {
      await mount(canvas,'jobs.wasm',{createWorker() {throw Error('worker denied');}});
      throw Error('Expected worker denial');
    } catch (e) { if (e.message !== 'worker denied') throw e; }
    window.session = await mount(canvas,'jobs.wasm',{
      onError:e => window.failure = e.message,
      createWorker:() => ({
        postMessage() { setTimeout(() => this.onerror({message:'worker crashed',preventDefault() {}})); },
        terminate() {}
      })
    });
  });
  await page.waitForFunction(() => session.closed);
  assert.deepEqual(await page.evaluate(() => [failure,session.workers,session.idle]),['worker crashed',0,true]);
}

server.listen(0, '127.0.0.1');
await new Promise(resolve => server.once('listening', resolve));
try {
  const hardware = process.argv.includes('--hardware');
  for (const type of (hardware && process.platform === 'win32' ? [chromium] : [chromium, firefox])) {
    const browser = await type.launch(hardware ? (type === chromium ?
      {args:['--enable-gpu'], ...(process.platform === 'win32' ? {channel:'chrome'} : {})} : {}) : {
      args: type === chromium ? ['--use-gl=angle', '--use-angle=swiftshader', '--enable-unsafe-swiftshader'] : [],
      firefoxUserPrefs: {'webgl.force-enabled':true, 'gfx.webrender.software':true}
    });
    try {
      const page = await browser.newPage({reducedMotion:'reduce'});
      await page.goto('http://127.0.0.1:' + server.address().port + '/');
      console.log(type.name(), browser.version(), await page.evaluate(() => {
        const gl = document.createElement('canvas').getContext('webgl2');
        const ext = gl?.getExtension('WEBGL_debug_renderer_info');
        return gl ? gl.getParameter(ext?.UNMASKED_RENDERER_WEBGL ?? gl.RENDERER) : 'no WebGL2';
      }));
      await page.evaluate(async () => {
        const {mount} = await import('./host.mjs');
        window.failure = '';
        window.session = await mount(document.querySelector('canvas'), 'jobs.wasm',
          {onError:e => window.failure = e.message});
      });
      await page.waitForFunction(() => session.closed);
      assert.deepEqual(await page.evaluate(() => [failure,session.workers,session.idle,session.frames >= 97]),['',0,true,true]);
      const peak = await page.evaluate(() => session.peakMemoryBytes);
      assert(peak > 16777216);
      console.log('Sampled UI and worker peak (bytes)',peak);
      await page.evaluate(async () => {
        const {mount} = await import('./host.mjs');
        window.indices = [];
        window.session = await mount(document.querySelector('canvas'), 'jobs.wasm', {
          createWorker() {
            const worker = new Worker('portable.mjs',{type:'module'});
            worker.addEventListener('message',({data}) => {
              if (data.id === 'pages') indices.push(data.sequence);
            });
            return worker;
          },
          onError:e => window.failure = e.message
        });
      });
      await page.waitForFunction(() => session.closed);
      assert.deepEqual(await page.evaluate(() => [failure,session.workers,indices.slice(0,4)]),
        ['',0,[1,2,3,4]]);
      if (process.argv.includes('--workers')) {
        await page.setViewportSize({width:520,height:320});
        const timing = await page.evaluate(async () => (await import('./profiles.mjs')).workerInput());
        console.log(type.name(),'Worker input',JSON.stringify(timing));
      }
      await interrupt(page);
      const results = await page.evaluate(async baseline => {
        const {graphics} = await import('./graphics.mjs');
        const {vectors, frames, scans} = await import('./profiles.mjs');
        graphics();
        return [...await vectors(), ...await frames(), ...baseline ? await scans() : []];
      },baseline);
      console.log(type.name(), JSON.stringify(results));
      await page.close();
      for (const scale of [1, 2]) {
        const reference = await trace(browser, scale);
        const firstFrames = new Map();
        await trace(browser, scale, reference);
        for (const renderer of ['software','webgl2']) {
          await widgets(browser,scale,renderer);
          await interactions(browser,server.address().port,scale,renderer);
          await navigation(browser,server.address().port,scale,renderer);
          await runCases(browser,server.address().port,scale,renderer,firstFrames);
        }
        console.log(type.name(), browser.version(), scale + 'x passed');
      }
    } finally { await browser.close(); }
  }
} finally { server.close(); }
