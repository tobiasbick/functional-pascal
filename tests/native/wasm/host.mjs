// [Documentation](../../../docs/pascal/program-structure/compiler/wasi.md)

import assert from 'node:assert/strict';
import { readFileSync, mkdtempSync, rmSync } from 'node:fs';
import { join } from 'node:path';
import { WASI } from 'node:wasi';

const directory = process.argv[2];
const guest = mkdtempSync(join(directory, 'files-'));

function run(name, args, expected, inject = {}) {
  const wasm = new WebAssembly.Module(readFileSync(join(directory, name + '.wasm')));
  assert.deepEqual(WebAssembly.Module.exports(wasm).map(x => x.name).sort(), ['_start', 'memory']);
  const names = WebAssembly.Module.imports(wasm).map(item => {
    assert.equal(item.module, 'wasi_snapshot_preview1');
    return item.name;
  });
  const wasi = new WASI({
    version: 'preview1', returnOnExit: true, args: [name, ...args],
    preopens: { '/data': guest }, env: { FPAS_TEST: 'Grüße' }
  });
  const host = { ...wasi.wasiImport };
  const events = [];
  const output = [[], [], []];
  let input = Buffer.from('Grüße!');
  const view = () => new DataView(instance.exports.memory.buffer);
  host.fd_write = (fd, vectors, count, result) => {
    if (fd > 2) return wasi.wasiImport.fd_write(fd, vectors, count, result);
    assert.equal(count, 1);
    const mem = view();
    const length = Math.min(2, mem.getUint32(vectors + 4, true));
    const offset = mem.getUint32(vectors, true);
    output[fd].push(...new Uint8Array(mem.buffer, offset, length));
    mem.setUint32(result, length, true);
    events.push('write' + fd);
    return 0;
  };
  host.fd_read = (fd, vectors, count, result) => {
    if (fd !== 0) return wasi.wasiImport.fd_read(fd, vectors, count, result);
    const mem = view();
    const length = Math.min(3, input.length, mem.getUint32(vectors + 4, true));
    new Uint8Array(mem.buffer, mem.getUint32(vectors, true), length).set(input.subarray(0, length));
    mem.setUint32(result, length, true);
    input = input.subarray(length);
    return 0;
  };
  host.fd_close = fd => {
    assert.ok(fd > 2);
    events.push('close');
    return wasi.wasiImport.fd_close(fd);
  };
  host.proc_exit = status => {
    events.push('exit');
    return wasi.wasiImport.proc_exit(status);
  };
  for (const [key, replace] of Object.entries(inject)) {
    assert.ok(names.includes(key));
    host[key] = (...args) => replace.call(wasi.wasiImport, view(), ...args);
  }
  const instance = new WebAssembly.Instance(wasm, { wasi_snapshot_preview1: host });
  assert.equal(wasi.start(instance), expected, name + ' ' + Buffer.from(output[2]).toString());
  return { events, names, out: Buffer.from(output[1]).toString(), err: Buffer.from(output[2]).toString() };
}

try {
  const normal = run('command', [], 37);
  assert.equal(normal.out, '-0.0\n');
  assert.equal(normal.err, 'stderr');
  assert.deepEqual(normal.names.sort(), ['args_get', 'args_sizes_get', 'fd_write', 'proc_exit']);
  assert.match(run('command', ['fail'], 1).err, /failure after exit request/);
  assert.equal(run('streams', [], 0).out, 'Grüße!');
  run('streams', ['bad'], 0, {
    fd_read(mem, fd, vectors, count, result) {
      mem.setUint32(result, 2, true);
      return 0;
    },
    fd_write: () => 0
  });
  run('services', ['fail'], 0, { random_get: () => 76 });
  run('services', ['invalid'], 0, {
    environ_get(mem, table, buffer) {
      const code = this.environ_get(table, buffer);
      mem.setUint8(buffer + 'FPAS_TEST='.length, 0xff);
      return code;
    }
  });
  const files = run('files', [], 0);
  assert.equal(files.events.filter(e => e === 'close').length, 5);
  const panic = run('files', ['panic'], 1);
  assert.equal(panic.events[0], 'close');
  assert.equal(panic.events.at(-1), 'exit');
  assert.equal(panic.events.filter(e => e === 'close').length, 1);
  assert.match(panic.err, /close before exit/);
  run('files', ['readonly'], 0, {
    path_open(mem, ...args) {
      const rights = args[5];
      return (rights & 64n) !== 0n ? 76 : this.path_open(...args);
    }
  });
  console.log('WASI host checks passed');
} finally {
  rmSync(guest, { recursive: true });
}
