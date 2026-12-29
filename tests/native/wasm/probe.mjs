// [Documentation](../../../docs/pascal/program-structure/compiler/web.md)

import {createCore, reserve, bytes} from './core.mjs';
import {magnitude} from './numbers.mjs';

function check(value) {
  if (!value) throw new Error('CUI boundary check failed');
}

// Run caller against the CUI module and return the size of the stable frame.
export function probe(module, caller) {
  // Match native CUI tick labels, toolbar sizes and rounded scrub values.
  for (const [value,letter,places,alternate,expected] of [
    [44,'g',6,false,'44'], [12.5,'g',6,true,'12.5000'], [0,'g',0,false,'0'],
    [0.0001,'g',6,false,'0.0001'], [0.00001,'G',6,false,'1E-05'],
    [999.875,'g',3,false,'1e+03'], [0.125,'f',2,false,'0.12'],
    [2.5,'f',0,true,'2.'], [3.5,'f',0,false,'4'], [100,'E',2,false,'1.00E+02'],
    [Number.MIN_VALUE,'g',6,false,'4.94066e-324'], [1e21,'f',0,false,'1000000000000000000000']
  ]) check(magnitude(value,letter,places,alternate) === expected);
  const browser = {copy() {}, caret() {}, emoji: () => 0, cursor() {}};
  const core = createCore(module, browser);
  const table = core.__indirect_function_table;
  check(!core.web_open() && !core.web_live());
  const partial = reserve(core, 3, 1);
  check(core.web_open() && !core.web_surface(0, 100, 1, 0));
  partial.release();
  check(!core.web_live());
  const {base, first, release} = reserve(core, 3, 1);
  const env = {...core, __memory_base: base, __table_base: first,
    __stack_pointer: new WebAssembly.Global({value:'i32', mutable:true}, base + 3*65536)};
  const app = new WebAssembly.Instance(caller, {env}).exports;
  check(table.get(first) && core.web_open() && core.web_surface(320, 120, 1, 0.016));
  const frame = () => bytes(core.memory, core.web_pixels(), 320*120*4).slice();
  check(app.probe(64));
  const before = frame();
  check(new Set(before).size > 8);
  const old = core.memory.buffer;
  const allocation = core.malloc(8*1024*1024);
  check(allocation && old !== core.memory.buffer);
  const next = core.memory.buffer;
  check(app.probe(16*1024*1024) && next !== core.memory.buffer);
  check(frame().every((byte, i) => byte === before[i]));
  core.free(allocation);
  release();
  check(!core.web_live() && table.get(first) === null);
  return before.length;
}

// Link program against the CUI module and return the size of its stable frame.
export async function fpProbe(module, program) {
  const {link} = await import('./core.mjs');
  const core = createCore(module, {copy() {}, caret() {}, emoji: () => 0, cursor() {}});
  let failed = false;
  try { await link(core, module); } catch { failed = true; }
  check(failed && !core.web_live());
  const limited = await link({...core, web_pages:() => 0}, program);
  check(core.web_surface(320,120,1,0.016));
  try {
    limited.call('frame');
    throw Error('Expected FPAS allocation failure');
  } catch (e) { check(e.message.includes('heap exhausted')); }
  try { limited.close(); } catch (e) {
    check(/heap exhausted|frame count/.test(e.message));
  }
  check(!core.web_live() && core.__indirect_function_table.get(limited.first) === null);
  const app = await link(core, program);
  check(core.web_live() === 3 && app.base % 65536 === 0 && app.first > 0);
  check(core.web_surface(320, 120, 1, 0.016));
  const frame = () => bytes(core.memory, core.web_pixels(), 320*120*4).slice();
  app.call('frame');
  const before = frame();
  check(new Set(before).size > 8);
  const old = core.memory.buffer;
  const allocation = core.malloc(8*1024*1024);
  check(allocation && old.byteLength <= core.memory.buffer.byteLength);
  const next = core.memory.buffer;
  app.call('frame');
  check(next !== core.memory.buffer);
  const leases = core.web_live();
  check(leases > 4 && !core.web_pages(268435456) && !core.web_pages(3));
  check(core.web_live() === leases);
  check(frame().every((byte, i) => byte === before[i]));
  core.free(allocation);
  app.close();
  check(!core.web_live() && core.__indirect_function_table.get(app.first) === null);
  return before.length;
}

// Check startup rollback when the embedding host has no worker service.
export async function rejectJob(module, program) {
  const {link} = await import('./core.mjs');
  const core = createCore(module, {copy() {}, caret() {}, emoji: () => 0, cursor() {}});
  let error;
  try { await link(core, program); } catch (e) { error = e; }
  check(error?.message.includes('Worker host unavailable') && !core.web_live());
}


// Drive the scheduler with controlled deliveries, including replies after termination.
export async function deliveries() {
  const {scheduler} = await import('./jobs.mjs');
  const workers = [], errors = [];
  let requests = 0;
  const jobs = scheduler(null,null,() => requests++,e => errors.push(e.message),() => {
    const worker = {
      messages:[], stops:0,
      postMessage(data) { this.messages.push(data); },
      terminate() { this.stops++; },
      emit(sequence, final=false) { this.onmessage({data:{...this.messages[0],sequence,final,memoryBytes:65536}}); }
    };
    workers.push(worker);
    return worker;
  });
  const start = n => jobs.start(n === 2 ? 6 : 5,'scan',BigInt(n),{nodes:[]});
  for (let i=1;i<=6;i++) start(i);
  check(workers.length === 4 && jobs.size === 6);
  workers[0].emit(1);
  const saved = jobs.current();
  workers[0].emit(1);
  check(jobs.memoryBytes === 65536 && requests === 1 && jobs.current() === saved && workers[0].messages.length === 1);
  jobs.cancel(1n);
  workers[0].emit(2,true);
  check(!jobs.memoryBytes && !jobs.current() && workers.length === 5 && workers[0].stops === 1);
  workers[1].emit(1);
  jobs.accept();
  workers[1].emit(1);
  check(!jobs.current() && workers[1].messages[1].sequence === 1);
  workers[1].emit(2,true);
  jobs.accept();
  check(workers[1].stops === 1 && workers.length === 6);
  workers[2].emit(2);
  workers[3].onerror({preventDefault() {},message:'crash'});
  workers[4].onmessageerror();
  check(errors.length === 3 && errors[1] === 'crash');
  workers[5].emit(1);
  jobs.close();
  jobs.close();
  check(!jobs.memoryBytes && !jobs.current() && !jobs.size && workers.every(w => w.stops === 1));
}
