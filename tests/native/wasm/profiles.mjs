// [Documentation](../../../docs/pascal/program-structure/compiler/web.md)

import {bytes, createCore, link, text} from './core.mjs';
import {webgl} from './webgl.mjs';

async function load(file) {
  const data = await (await fetch(file + '.wasm')).arrayBuffer();
  return {module:await WebAssembly.compile(data), size:data.byteLength};
}

function median(data) {
  return data.sort((a,b) => a-b)[Math.floor(data.length/2)];
}

// Compare kernel results and failure sites. Time instantiation separately from execution.
export async function vectors() {
  const results = [];
  let previous;
  for (const profile of ['scalar', 'simd128']) {
    const {module, size} = await load('vectors-' + profile);
    const start = [], run = [];
    let peak = 0;
    for (let batch = 0; batch < 7; batch++) {
      const t = performance.now();
      const instances = Array.from({length:16}, () => new WebAssembly.Instance(module).exports);
      const ready = performance.now();
      for (const app of instances) {
        if (app.fpas_main() !== 0 || app.fpas_error()) throw Error('Incorrect vector result');
        peak = Math.max(peak, app.memory.buffer.byteLength);
      }
      start.push((ready-t)/instances.length);
      run.push((performance.now()-ready)/instances.length);
    }
    const short = new WebAssembly.Instance((await load('short-' + profile)).module).exports;
    if (short.fpas_main() !== -1) throw Error('Unchecked short span');
    // The failed program retains the source and writable copy until its arena is reused.
    // Identify each 80-byte array header by size and length. Slot zero precedes the failed span.
    const slots = new BigUint64Array(short.memory.buffer);
    let arrays = 0;
    for (let i = 10; i + 16 <= slots.length; i++) {
      if (slots[i-9] !== 208n || slots[i-8] !== 16n || slots[i] !== 1n) continue;
      for (let j = 0; j < 16; j++) {
        if (slots[i+j] !== BigInt(j+1)) throw Error('Partial vector store');
      }
      arrays++;
    }
    if (arrays < 2) throw Error('Missing short span storage');
    const p = short.fpas_error();
    const error = text(short.memory, p+4, new DataView(short.memory.buffer).getUint32(p,true));
    if (!error.includes('Lanes.Fill: span outside array') || (previous && error !== previous))
      throw Error(error);
    previous = error;
    results.push({profile, size, peak, start:median(start), run:median(run)});
  }
  return results;
}

function summary(times) {
  const p50 = median(times);
  return {p50, p95:times[Math.ceil(times.length*0.95)-1], min:times[0], max:times.at(-1)};
}

// Use the same input with the previous and current SIMD emitters.
export async function scans() {
  const groups = await Promise.all(['scalar','old','simd128'].map(async profile =>
    ({profile, ...await load('scan-' + profile), times:[], init:[], peak:0})));
  for (let batch = 0; batch < 22; batch++) {
    for (const group of groups) {
      const t = performance.now();
      const instances = Array.from({length:8}, () => new WebAssembly.Instance(group.module).exports);
      const ready = performance.now();
      for (const app of instances) {
        if (app.fpas_main() || app.fpas_error()) throw Error('Incorrect scan result');
        group.peak = Math.max(group.peak, app.memory.buffer.byteLength);
      }
      if (batch >= 2) {
        group.times.push((performance.now()-ready)/instances.length);
        group.init.push((ready-t)/instances.length);
      }
    }
    groups.push(groups.shift());
  }
  return groups.map(({profile,size,times,init,peak}) =>
    ({profile,size,peak,init:median(init),...summary(times)}));
}

// Compare the same 520 by 320 software and WebGL2 scene without animation frame delays.
// Measure explicit readback separately. Measure startup from compiled modules to the first image.
export async function frames() {
  const cui = await load('cui-wasm32'), sample = await load('sample');
  const results = [];
  for (const profile of ['software', 'webgl2']) {
    const canvas = document.createElement('canvas');
    canvas.width = 520;
    canvas.height = 320;
    const target = canvas.getContext('2d', {willReadFrequently:true});
    const t = performance.now();
    const gpu = profile === 'webgl2' ? webgl(() => core.memory, () => {}) : null;
    if (!gpu && profile === 'webgl2') throw Error('WebGL2 required for comparison');
    const core = createCore(cui.module, {
      copy() {}, caret() {}, emoji:() => 0, cursor() {}, ...gpu?.hooks
    });
    const app = await link(core, sample.module, () => 1000);
    function frame(read) {
      if (!core.web_surface(520,320,1,1/60)) throw Error('Invalid surface');
      app.call('frame');
      if (gpu) {
        if (!gpu.present(target, core.web_draw())) throw Error('WebGL2 failed');
      } else {
        const raw = bytes(core.memory, core.web_pixels(), 520*320*4);
        target.putImageData(new ImageData(new Uint8ClampedArray(raw.buffer, raw.byteOffset, raw.length),520,320),0,0);
      }
      if (read) target.getImageData(0,0,1,1);
      if (!core.web_stage(10,0,0,0,0)) throw Error('Cannot commit');
      app.call('event');
    }
    try {
      frame(true);
      const start = performance.now()-t;
      for (const read of [false,true]) {
        const run = [];
        for (let batch = 0; batch < 21; batch++) {
          const at = performance.now();
          for (let i = 0; i < 5; i++) frame(read);
          if (batch) run.push((performance.now()-at)/5);
        }
        results.push({profile, read, size:cui.size+sample.size, peak:core.memory.buffer.byteLength,
          start, ...summary(run)});
      }
    } finally { app.close(); gpu?.close(); }
  }
  return results;
}

// Measure wheel input before the first command reply. Report sessions that miss this window.
export async function workerInput() {
  const {mount} = await import('./host.mjs');
  const program = await load('jobs'), core = await load('cui-wasm32');
  const canvas = document.querySelector('canvas');
  const times = [], startup = [], first = [];
  let peak = 0, workerPeak = 0, early = 0;
  for (let run = 0; run < 7; run++) {
    let failure, received;
    const t = performance.now();
    const session = await mount(canvas,program.module,{
      core:core.module, onError:error => failure = error,
      createWorker(url) {
        const worker = new Worker(url,{type:'module'});
        worker.addEventListener('message',({data}) => {
          if (run >= 2) workerPeak = Math.max(workerPeak,data.memoryBytes || 0);
          if (data.kind === 'command') received ??= performance.now()-t;
        });
        return worker;
      }
    });
    async function until(ready) {
      for (let i=0;i<600;i++) {
        if (failure) throw failure;
        if (ready()) return;
        await new Promise(resolve => requestAnimationFrame(resolve));
      }
      throw Error('Worker input timeout');
    }
    try {
      await until(() => session.frames > 0);
      const start = performance.now(), before = session.frames;
      canvas.dispatchEvent(new WheelEvent('wheel',{clientX:160,clientY:280,deltaY:320,cancelable:true}));
      await until(() => session.frames > before);
      if (run >= 2) {
        times.push(performance.now()-start);
        startup.push(start-t);
        if (received === undefined) early++;
      }
      await until(() => session.closed);
      if (received === undefined || session.workers) throw Error('Missing reply or worker cleanup');
      if (run >= 2) {
        first.push(received);
        peak = Math.max(peak,session.peakMemoryBytes);
      }
    } finally { session.close(); }
  }
  return {size:program.size+core.size,start:median(startup),first:median(first),
    peak,workerPeak,early,count:times.length,...summary(times)};
}
