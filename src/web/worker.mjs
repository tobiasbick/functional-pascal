// [Documentation](../../docs/pascal/program-structure/compiler/web.md)

import {createCore,link} from './core.mjs';
import {maxBytes,maxObjects} from './transfer.mjs';

// Each worker executes one checked closure. No DOM, shared memory or UI callbacks.
self.onmessage = async ({data}) => {
  const {core,program,payload,...token} = data;
  const suspend = typeof WebAssembly.Suspending === 'function' && typeof WebAssembly.promising === 'function';
  let first, last, step, total = 0, count = 0;
  let sequence = 0, closed = false;
  function post() {
    const item = first;
    if (item.final && !closed) return;
    self.postMessage({...token,sequence:++sequence,memoryBytes:item.memoryBytes,final:item.final,payload:item.payload},item.payload.nodes);
  }
  self.onmessage = ({data:ack}) => {
    if (!first || !ack || ack.sequence !== sequence || Object.keys(token).some(k => token[k] !== ack[k])) return;
    const item = first;
    first = item.next;
    if (!first) last = undefined;
    total -= item.size;
    count -= item.payload.nodes.length;
    item.resume?.(0n);
    if (first) post();
  };
  try {
    if (token.version !== 1 || typeof token.generation !== 'bigint') throw Error('Invalid worker request');
    const deny = () => {throw Error('UI service called in worker');};
    const instance = createCore(core,{cursor:deny,copy:deny,caret:deny,emoji:deny});
    // The program also contains the UI entry point. Link its file imports
    // without transferring a browser selection or a write capability.
    const app = await link({...instance,cui_web_file_start:deny,cui_web_file_receive:deny},program,undefined,{
      worker:true, suspend, current:() => ({payload}),
      reply(final,value,indexed) {
        // JSPI suspends the producer at Emit. Other engines retain a bounded burst.
        const size = value.nodes.reduce((n,buffer) => n + buffer.byteLength,0);
        total += size;
        count += value.nodes.length;
        if (total > maxBytes || count > maxObjects) throw Error('Worker output limit reached without JSPI');
        const item = {final,payload:value,size,memoryBytes:instance.memory.buffer.byteLength};
        if (last) last.next = item;
        else first = item;
        last = item;
        if (first === item) post();
        if (indexed) {
          if (step) throw Error('Multiple replies in a generator step');
          step = new Promise(resolve => item.resume = resolve);
        } else if (suspend && !final) return new Promise(resolve => item.resume = resolve);
        return 0n;
      }
    });
    // The generator has returned to the host. Resume the next index only after admission.
    while (step) {
      await step;
      step = undefined;
      await app.call('event');
    }
    await app.close();
    closed = true;
    if (first?.final) post();
  } catch (error) {
    self.postMessage({...token,sequence:sequence+1,error:String(error.message || error)});
  }
};
