// [Documentation](../../docs/pascal/program-structure/compiler/web.md)

import {bytes, text, createCore, link} from './core.mjs';
import {webgl} from './webgl.mjs';
import {scheduler} from './jobs.mjs';
import {fileInput} from './files.mjs';
import {fileAccess} from './file-access.mjs';
import {controls} from './widgets/controls.mjs';
import {listen} from './input.mjs';

const encoder = new TextEncoder();
const cursors = ['default','pointer','text','ew-resize','ns-resize','move','not-allowed'];

// Use the same nearest-even rounding as Std.Math.Round for fractional CSS pixels.
function pixels(value) {
  const lower = Math.floor(value);
  return value - lower === 0.5 && lower % 2 === 0 ? lower : Math.round(value);
}

async function compile(source) {
  if (source instanceof WebAssembly.Module) return source;
  const response = await fetch(source);
  if (!response.ok) throw new Error('Cannot load ' + source);
  return WebAssembly.compile(await response.arrayBuffer());
}

// Mount one FPAS program on canvas. Return an idempotent close operation and frame statistics.
export async function mount(canvas, program, options = {}) {
  const [module, application] = await Promise.all([
    compile(options.core ?? new URL('cui-wasm32.wasm', import.meta.url)), compile(program)
  ]);
  const context = canvas.getContext('2d');
  if (!context) throw new Error('Canvas 2D unavailable');
  const controller = new AbortController();
  const clock = options.clock ?? (() => performance.now());
  const clipboard = options.clipboard ?? navigator.clipboard;
  const edit = document.createElement('textarea');
  edit.setAttribute('aria-label', canvas.getAttribute('aria-label') || 'Application input');
  edit.style.cssText = 'position:fixed;opacity:0;width:1px;height:1px;padding:0;pointer-events:none';
  const renderer = options.renderer ?? 'software';
  if (!['software','webgl2'].includes(renderer)) throw Error('Unknown CUI renderer');
  const pickers = {};
  let core, app, gpu, fields, access, inputTarget;
  let peakMemoryBytes = 0;
  function sample() {
    const current = core.memory.buffer.byteLength + jobs.memoryBytes;
    peakMemoryBytes = Math.max(peakMemoryBytes,current);
    return current;
  }
  let frame = null, timer = null, previous, frames = 0;
  let queue = [];
  function failed(error) {
    if (controller.signal.aborted) return;
    try { close(); } finally {
      if (options.onError) options.onError(error);
      else throw error;
    }
  }
  const jobs = scheduler(module,application,request,failed,options.createWorker);
  if (renderer === 'webgl2') {
    try { gpu = webgl(() => core.memory, request); } catch { gpu = null; }
  }
  const services = {
    ...gpu?.hooks,
    copy(ptr, length) {
      const value = text(core.memory, ptr, length);
      queueMicrotask(async () => {
        if (controller.signal.aborted) return;
        try { await clipboard.writeText(value); } catch { send(9); }
      });
    },
    cursor(shape) { canvas.style.cursor = cursors[shape] ?? cursors[0]; },
    caret(x, y, height) {
      const rect = canvas.getBoundingClientRect();
      edit.style.left = rect.left + x + 'px';
      edit.style.top = rect.top + y + 'px';
      edit.style.height = Math.max(1, height) + 'px';
    },
    emoji(ptr, length, size, target) {
      const glyph = text(core.memory, ptr, length);
      const tile = document.createElement('canvas');
      tile.width = tile.height = size;
      const ctx = tile.getContext('2d');
      if (!ctx) return 0;
      ctx.font = size * 0.8 + 'px sans-serif';
      ctx.textAlign = 'center';
      ctx.textBaseline = 'middle';
      ctx.fillText(glyph, size / 2, size / 2);
      bytes(core.memory, target, size * size * 4).set(ctx.getImageData(0,0,size,size).data);
      return 1;
    }
  };
  try {
    core = createCore(module, services);
    access = fileAccess(core,canvas,controller.signal,request,options);
    fields = controls(core,edit,options,pickers,controller.signal,request,activate,
      (run,{focus=false,barrier=true}={}) => {
        if (focus) inputTarget();
        queue.push({run,focus,barrier});
        request();
      });
    app = await link({...fields.imports,...access.imports}, application, clock, jobs);
    sample();
  } catch (error) {
    controller.abort();
    jobs.close();
    gpu?.close();
    throw error;
  }
  function close() {
    if (controller.signal.aborted) return;
    sample();
    controller.abort();
    if (frame !== null) cancelAnimationFrame(frame);
    clearTimeout(timer);
    timer = frame = null;
    queue = [];
    edit.remove();
    if (document.fullscreenElement === canvas) document.exitFullscreen().catch(() => {});
    canvas.style.cursor = '';
    jobs.close();
    try { app.close(); } finally { gpu?.close(); }
  }
  function request() {
    if (controller.signal.aborted || frame !== null) return;
    clearTimeout(timer);
    timer = null;
    frame = requestAnimationFrame(draw);
  }
  function send(kind, a = 0, b = 0, mods = 0, string = '') {
    if (controller.signal.aborted) return;
    const data = encoder.encode(string);
    if (data.length >= 65536) throw new RangeError('CUI event exceeds 65535 bytes');
    queue.push({kind,a,b,mods,data});
    request();
  }
  function activate() {
    // Finish the confirmed control's Enter press before a later request
    // can move focus. A second click may already be waiting in the queue.
    const enter = {kind:5,a:2,mods:0,data:[]};
    queue.unshift({...enter,b:1},{...enter,b:0,barrier:true});
    request();
  }
  function deliver({kind,a,b,mods,data}) {
    if (data.length) bytes(core.memory, core.web_text(), data.length).set(data);
    if (!core.web_stage(kind,a,b,mods,data.length)) throw new Error('Invalid CUI event');
    return app.call('event');
  }
  function draw() {
    frame = null;
    try {
      const scale = devicePixelRatio;
      const rect = canvas.getBoundingClientRect();
      const w = pixels(rect.width * scale), h = pixels(rect.height * scale);
      if (!w || !h) return;
      const now = clock();
      const delta = previous === undefined ? 1/60 : Math.max(0,Math.min(3600,(now-previous)/1000));
      previous = now;
      if (!core.web_surface(w,h,scale,delta)) throw new Error('Invalid CUI surface');
      const batch = queue;
      queue = [];
      sample();
      let typed = false, focused = false, chord;
      for (const [index,item] of batch.entries()) {
        // CUI applies text to the focus owner at submission time. Commit the
        // text before a later focus change, even within a single browser frame.
        // A shortcut reads the modifiers at submission. Do not let a
        // modifier release in the same animation frame erase that chord.
        if ((item.run && (focused || chord !== undefined)) ||
            (typed && (item.run || item.kind === 2 || (item.kind === 5 && item.b))) ||
            (chord !== undefined && item.kind === 5 && item.mods !== chord)) {
          queue = batch.slice(index).concat(queue);
          request();
          break;
        }
        typed ||= item.kind === 6 || item.kind === 8;
        if (item.focus) focused = true;
        if (item.kind === 5 && item.a && item.b) chord = item.mods;
        if (item.run) item.run();
        else if (deliver(item) === 2) return close();
        // A drop or an accessible activation needs its own submission.
        if (item.barrier && index + 1 < batch.length) {
          queue = batch.slice(index + 1).concat(queue);
          request();
          break;
        }
      }
      fields.before();
      const action = app.call('frame');
      if (action === 2) return close();
      inputTarget(fields.update());
      sample();
      if (canvas.width !== w || canvas.height !== h) { canvas.width = w; canvas.height = h; }
      if (!gpu?.present(context, core.web_draw())) {
        const pointer = core.web_pixels();
        if (!pointer) throw Error('No completed CUI frame');
        const rgba = bytes(core.memory, pointer, w*h*4);
        context.putImageData(new ImageData(new Uint8ClampedArray(rgba.buffer,rgba.byteOffset,rgba.length),w,h),0,0);
      }
      fields.presented();
      frames++;
      const committed = deliver({kind:10,a:0,b:0,mods:0,data:[]});
      if (committed === 2) return close();
      const delay = core.web_ui(5,0,0,0);
      if (action === 1 || committed === 1 || delay === 0) request();
      else if (delay > 0) timer = setTimeout(request,delay);
    } catch (error) {
      failed(error);
    }
  }
  try {
    Object.assign(pickers,fileInput(canvas,core,controller.signal,(run,drop) => {
      queue.push({run,barrier:drop});
      request();
    },options,fields,access));
    canvas.after(edit);
    const inputs = fields.mount();
    const motion = matchMedia('(prefers-reduced-motion: reduce)');
    const syncMotion = () => {
      core.cui_set_reduced_motion(core.web_context(),Number(motion.matches));
      request();
    };
    motion.addEventListener('change',syncMotion,{signal:controller.signal});
    syncMotion();
    inputTarget = listen(canvas, edit, inputs, controller.signal, send, request, clipboard, options.touchScroll);
    window.addEventListener('pagehide', close, {signal:controller.signal});
  } catch (error) { close(); throw error; }
  return {close, ...pickers,
    async fullscreen(active = true) {
      if (controller.signal.aborted) throw Error('Closed FPAS session');
      if (active) await canvas.requestFullscreen();
      if ((!active || controller.signal.aborted) && document.fullscreenElement === canvas)
        await document.exitFullscreen();
    },
    get memoryBytes() {return controller.signal.aborted ? 0 : sample();},
    get peakMemoryBytes() {return peakMemoryBytes;},
    get renderer() { return gpu?.active ? 'webgl2' : 'software'; },
    get workers() {return jobs.size;},
    get frames() {return frames;}, get idle() {return frame === null && timer === null;},
    get closed() {return controller.signal.aborted;}};
}
