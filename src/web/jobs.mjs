// [Documentation](../../docs/pascal/program-structure/compiler/web.md)

let serial = 0;

// One outstanding packet per worker. The UI acknowledges only after MVU admission.
export function scheduler(core, program, request, fail, create = url => new Worker(url,{type:'module'})) {
  const session = ++serial;
  const active = new Map(), queue = [], waiting = [];
  let stopped = false, running = 0;
  function cancel(generation) {
    const job = active.get(generation);
    if (!job) return;
    active.delete(generation);
    if (job.worker) {
      job.worker.terminate();
      running--;
    }
    const index = queue.findIndex(entry => entry.job === job);
    if (index >= 0) queue.splice(index,1);
    const pending = waiting.indexOf(job);
    if (pending >= 0) waiting.splice(pending,1);
    pump();
  }
  function pump() {
    while (!stopped && running < 4 && waiting.length) {
      const job = waiting.shift();
      const {token,payload} = job;
      const worker = create(new URL('./worker.mjs',import.meta.url));
      job.worker = worker;
      running++;
      const live = () => active.get(token.generation) === job;
      worker.onerror = event => {
        event.preventDefault();
        if (live()) fail(Error(event.message || 'FPAS worker crashed'));
      };
      worker.onmessageerror = () => { if (live()) fail(Error('Unreadable worker reply')); };
      worker.onmessage = ({data}) => {
        if (!live()) return;
        if (!data || Object.keys(token).some(key => data[key] !== token[key]) ||
            !Number.isSafeInteger(data.sequence) || data.sequence < 1)
          return fail(Error('Invalid worker envelope'));
        if (data.error) return fail(Error(data.error));
        if (data.sequence <= job.sequence) return;
        if (job.pending || data.sequence !== job.sequence+1 ||
            typeof data.final !== 'boolean' || !Array.isArray(data.payload?.nodes))
          return fail(Error('Invalid worker sequence or payload'));
        if (data.memoryBytes !== undefined) {
          if (!Number.isSafeInteger(data.memoryBytes) || data.memoryBytes < 0 ||
              data.memoryBytes > 268435456 || data.memoryBytes % 65536)
            return fail(Error('Invalid worker memory size'));
          job.memoryBytes = data.memoryBytes;
        }
        job.pending = true;
        job.sequence++;
        queue.push({job,payload:data.payload,final:data.final});
        request();
      };
      worker.postMessage({...token, core, program, payload},payload.nodes);
      job.payload = null;
    }
  }
  return {
    start(kind,id,generation,payload) {
      if (stopped || active.has(generation) || active.size >= 64) throw Error('Cannot start FPAS worker');
      const token = {version:1,session,kind,id,generation};
      const job = {token,payload,sequence:0};
      active.set(generation,job);
      waiting.push(job);
      pump();
    },
    cancel,
    current: () => queue[0],
    accept() {
      const {job,final} = queue.shift();
      if (final) cancel(job.token.generation);
      else {
        job.pending = false;
        job.worker.postMessage({...job.token,sequence:job.sequence});
      }
      if (queue.length) request();
    },
    close() {
      stopped = true;
      for (const generation of active.keys()) cancel(generation);
    },
    get size() {return active.size;},
    get memoryBytes() {
      let total = 0;
      for (const job of active.values()) total += job.memoryBytes ?? 0;
      return total;
    }
  };
}
