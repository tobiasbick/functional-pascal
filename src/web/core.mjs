// [Documentation](../../docs/pascal/program-structure/compiler/web.md)

import {channel,dataOffset} from './transfer.mjs';
import {magnitude} from './numbers.mjs';

const version = 0x01060005;
const encoder = new TextEncoder();
const decoder = new TextDecoder('utf-8', { fatal: true });

// Return a fresh checked view of count bytes at the unsigned wasm32 pointer.
export function bytes(memory, pointer, count) {
  const offset = pointer >>> 0;
  if (!Number.isSafeInteger(count) || count < 0 || count > memory.buffer.byteLength - offset)
    throw new RangeError('Invalid shared memory range');
  return new Uint8Array(memory.buffer, offset, count);
}

// Decode a borrowed UTF-8 span before returning to the module.
export function text(memory, pointer, count) {
  return decoder.decode(bytes(memory, pointer, count));
}

// Instantiate the pinned CUI module with synchronous browser services.
export function createCore(module, browser) {
  let core;
  const env = {
    js_abort() { throw new Error('CUI aborted'); },
    js_write(fd, ptr, len) { console.warn(text(core.memory, ptr, len)); },
    js_fmt_float(value, conversion, precision, alt, ptr, cap) {
      if (cap <= 0) return 0;
      const digits = magnitude(value,String.fromCharCode(conversion),precision,alt);
      const out = bytes(core.memory,ptr,cap);
      // The C shim reads exactly the returned number of bytes from its scratch buffer.
      const {written} = encoder.encodeInto(digits,out.subarray(0,cap-1));
      out[written] = 0;
      return written;
    },
    js_parse_float: (ptr,len) => parseFloat(text(core.memory,ptr,len)),
    js_date_now: () => Date.now(),
    js_perf_now: () => performance.now(),
    js_tz_offset: ms => -new Date(ms).getTimezoneOffset(),
    math_fmod: (a, b) => a % b
  };
  for (const key of ['sin','cos','tan','asin','acos','atan','sinh','cosh','tanh',
    'expm1','log','log10','log2','log1p','exp','cbrt','atan2','pow','hypot']) env['math_' + key] = Math[key];
  const hooks = {texture_create() {}, texture_update() {}, texture_destroy() {}, ...browser};
  core = new WebAssembly.Instance(module, {env, browser:hooks}).exports;
  if (core.web_version?.() !== version || typeof core.web_draw !== 'function' || core.__indirect_function_table.get(0) !== null)
    throw new Error('Incompatible CUI core');
  return core;
}

// Reserve disjoint pages and callback slots. Roll back in reverse order on failure.
export function reserve(core, pages, slots) {
  if (!Number.isInteger(pages) || pages < 1 || pages > 1024 ||
      !Number.isInteger(slots) || slots < 1 || slots > 65536)
    throw new RangeError('Invalid FPAS reservation');
  const table = core.__indirect_function_table;
  const base = core.web_reserve(pages * 65536) >>> 0;
  if (!base) throw new Error('Cannot reserve FPAS memory');
  let first;
  try {
    if (base % 65536) throw new Error('Misaligned FPAS memory');
    bytes(core.memory, base, pages * 65536);
    first = table.grow(slots);
  } catch (error) {
    core.web_release();
    throw error;
  }
  let live = true;
  return {base, first, release() {
    if (!live) return;
    live = false;
    core.web_close();
    for (let i = 0; i < slots; i++) table.set(first + i, null);
    core.web_release();
  }};
}

// Link a verified web-wasm32 application. Release all resources on initialization failure.
export async function link(core, program, clock = () => performance.now(), jobs) {
  const sections = WebAssembly.Module.customSections(program, 'FPASWEB2');
  if (sections.length !== 1 || sections[0].byteLength !== 20) throw new Error('Missing FPAS web layout');
  const layout = new DataView(sections[0]);
  const word = i => layout.getUint32(i * 4, true);
  const pages = word(1), data = word(2), stack = word(3), slots = word(4);
  if (word(0) !== version || data !== dataOffset || data >= pages * 65536 || stack < 8736 ||
      stack >= data || stack % 8 || slots < 2) throw new Error('Incompatible FPAS web layout');
  const total = pages + 4;
  const region = reserve(core, total, slots);
  const {base, first} = region;
  try {
    const io = channel(core.memory, base, base+stack, base+pages*65536,
      size => app.fpas_alloc(size), jobs);
    const exchange = jobs?.suspend ? new WebAssembly.Suspending(io) : io;
    const app = (await WebAssembly.instantiate(program, {
      cui: core,
      browser: {exchange, clock: () => BigInt(Math.floor(clock() * 1e6))},
      layout: {base, data: base + data, table: first, stack: base + stack,
        heap: base + pages * 65536, limit: base + total * 65536 - 8}
    })).exports;
    for (const name of ['start','event','frame','close','error','alloc'])
      if (typeof app['fpas_' + name] !== 'function') throw new Error('Missing FPAS entry ' + name);
    if (!jobs?.worker && !core.web_open()) throw new Error('Cannot create CUI context');
    let live = true;
    function call(name) {
      if (!live) throw new Error('Closed FPAS session');
      if (jobs?.suspend) return WebAssembly.promising(app['fpas_' + name])().then(checked);
      const status = app['fpas_' + name]();
      return checked(status);
    }
    function checked(status) {
      const p = app.fpas_error() >>> 0;
      if (p) {
        const size = new DataView(core.memory.buffer).getUint32(p, true);
        throw new Error(text(core.memory, p + 4, size));
      }
      return status;
    }
    await call('start');
    return {base, first, call, close() {
      if (!live) return;
      if (jobs?.suspend) {
        live = false;
        return WebAssembly.promising(app.fpas_close)().then(checked).finally(region.release);
      }
      try { call('close'); } finally { live = false; region.release(); }
    }};
  } catch (error) {
    region.release();
    throw error;
  }
}
