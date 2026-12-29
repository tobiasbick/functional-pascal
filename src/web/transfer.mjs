// [Documentation](../../docs/pascal/program-structure/compiler/web.md)

// Start of static data after the diagnostic record and browser shadow stack.
export const dataOffset = 1048576;
// Maximum serialized bytes in one packet or a buffered stream.
export const maxBytes = 32 * 1024 * 1024;
// Maximum object count in one packet or a buffered stream.
export const maxObjects = 65536;

function check(ok) {
  if (!ok) throw Error('Invalid FPAS worker value');
}

function fields(view, start, size, base, heap, visit) {
  const count = view.getUint32(start + 16, true);
  const map = view.getUint32(start + 24, true);
  if (!map) return;
  check(map >= base + dataOffset && map + 8 <= heap && count <= (size - 80) / 8);
  const width = view.getUint32(map, true);
  check(width && map + 8 + width <= heap);
  for (let i = 0; i < count; i++) {
    // Match the collector. Even codes can describe inline float values.
    if (view.getUint8(map + 8 + i % width) & 1) visit(80 + i * 8);
  }
}

// Install the pin table in the last 64 root slots of the global shadow frame.
export function channel(memory, base, stack, heap, allocate, jobs) {
  const pins = new Map(), free = Array.from({length:64}, (_,i) => stack - (i+1)*8);
  let serial = 0;

  function pin(value, type, managed) {
    if (!free.length) throw Error('FPAS pin table full');
    const slot = free.pop();
    if (managed) new DataView(memory.buffer).setBigUint64(slot, value, true);
    pins.set(++serial, {slot, value, type, managed});
    return BigInt(serial);
  }

  // Number reachable objects from one. Store map offsets relative to the module base.
  function pack(handle) {
    const item = pins.get(handle);
    check(item?.managed);
    const view = new DataView(memory.buffer);
    const ids = new Map(), pending = [], nodes = [];
    let total = 0;
    function intern(value) {
      if (!value) return 0n;
      const p = Number(value);
      check(p >= base + dataOffset && !(p % 8) && p <= view.byteLength - 80);
      if (!ids.has(p)) {
        check(ids.size < maxObjects);
        pending.push(p);
        ids.set(p, BigInt(pending.length));
      }
      return ids.get(p);
    }
    intern(item.value);
    for (const p of pending) {
      const size = view.getUint32(p + 8, true);
      total += size;
      check(size >= 80 && total <= maxBytes && p + size <= view.byteLength);
      const raw = memory.buffer.slice(p,p+size);
      const data = new DataView(raw);
      data.setBigUint64(0,0n,true);
      data.setBigUint64(64,0n,true);
      fields(view,p,size,base,heap,offset => {
        data.setBigUint64(offset,intern(view.getBigUint64(p+offset,true)),true);
      });
      const map = data.getUint32(24,true);
      if (map) data.setBigUint64(24,BigInt(map-base),true);
      nodes.push(raw);
    }
    return {type:item.type, nodes};
  }

  function unpack({type,nodes}) {
    check(Number.isInteger(type) && Array.isArray(nodes) && nodes.length && nodes.length <= maxObjects);
    let total = 0;
    const offsets = [0];
    for (const raw of nodes) {
      check(raw instanceof ArrayBuffer && raw.byteLength >= 80);
      const size = raw.byteLength;
      total += size;
      check(total <= maxBytes && new DataView(raw).getBigUint64(8,true) === BigInt(size));
      const p = allocate((size+7)&~7);
      check(p >= heap && p+size <= memory.buffer.byteLength);
      offsets.push(p);
    }
    // No managed safepoint between reservation and registration of the root.
    const view = new DataView(memory.buffer);
    nodes.forEach((raw,i) => {
      const p = offsets[i+1];
      new Uint8Array(memory.buffer,p,raw.byteLength).set(new Uint8Array(raw));
      view.setUint32(p-4,0x80000000,true);
      const map = view.getBigUint64(p+24,true);
      check(!map || (map >= BigInt(dataOffset) && map < BigInt(heap-base)));
      if (map) view.setBigUint64(p+24,map+BigInt(base),true);
      fields(view,p,raw.byteLength,base,heap,offset => {
        const index = Number(view.getBigUint64(p+offset,true));
        check(index < offsets.length);
        view.setBigUint64(p+offset,BigInt(offsets[index]),true);
      });
    });
    return pin(BigInt(offsets[1]),type,true);
  }

  return function exchange(code,value,id,handle) {
    if (code === 1) return pin(value,id,handle);
    if (code === 2 || code === 3) {
      const item = pins.get(Number(value));
      if (!item || (code === 2 && item.type !== id)) throw Error('FP5206: Invalid FPAS pin');
      if (code === 2) return item.value;
      new DataView(memory.buffer).setBigUint64(item.slot,0n,true);
      pins.delete(Number(value));
      free.push(item.slot);
      return 0n;
    }
    if (code === 4) return jobs?.worker ? 1n : 0n;
    if (code === 5 || code === 6) {
      if (!jobs?.start) throw Error('Worker host unavailable');
      const length = new DataView(memory.buffer).getUint32(id+16,true);
      const key = new TextDecoder('utf-8',{fatal:true}).decode(new Uint8Array(memory.buffer,id+80,length));
      jobs.start(code === 6 ? 'subscription' : 'command', key, value, pack(handle));
    } else if (code === 7) jobs?.cancel?.(value);
    else if (code === 8 || code === 9 || code === 13) return jobs.reply(code === 9,pack(handle),code === 13);
    else if (code === 10) return unpack(jobs.current().payload);
    else if (code === 11) jobs.accept();
    else if (code === 12) return jobs?.current?.() ? 1n : 0n;
    else throw Error('Unknown FPAS worker operation');
    return 0n;
  };
}
