// [Documentation](../../docs/pascal/program-structure/compiler/web.md)

import {bytes} from './core.mjs';
import {thumbnail} from './avatar.mjs';

const encoder = new TextEncoder();

// A directory input returns paths relative to the parent of the chosen
// directory. Strip that shared first component. Never retain a host path.
function selection(files,folder) {
  if (files.length > (folder ? 1024 : 64)) throw RangeError('Too many files');
  const entries = new Map(), names = [], directories = new Set();
  let remaining = 65535, root;
  for (const file of files) {
    if (!file.name || file.name.length > 1021 || /[\\/\0]/.test(file.name))
      throw RangeError('Invalid file name');
    let name = file.name;
    if (folder) {
      const path = file.webkitRelativePath;
      if (!path || path.length > 2045 || /[\\\0]/.test(path))
        throw RangeError('Invalid folder path');
      const parts = path.split('/');
      const top = parts.shift();
      root ??= top;
      if (!top || top !== root || top === '.' || top === '..' || parts.at(-1) !== file.name)
        throw RangeError('Invalid folder root');
      name = parts.join('/');
    }
    const parts = name.split('/');
    if (parts.some(s => !s || s === '.' || s === '..') || entries.has(name) || directories.has(name))
      throw RangeError('Invalid or ambiguous file name');
    const encoded = encoder.encode(name);
    remaining -= encoded.length + 1;
    if (encoded.length > 1021 || remaining < 0) throw RangeError('File names too long');
    for (let i=name.indexOf('/');i>=0;i=name.indexOf('/',i+1)) {
      const parent = name.slice(0,i);
      if (entries.has(parent)) throw RangeError('Ambiguous directory');
      directories.add(parent);
    }
    entries.set(name,file);
    names.push(encoded);
  }
  return {entries,names};
}

// CUI copies the names before it returns. A folder changes the browser
// listing only. A flat selection also delivers a CUI drop at the pointer.
function drop(core, names, files, x, y, folder) {
  const metadata = (names.length * 4 + 7) & ~7;
  const start = metadata + names.length * 16;
  const size = names.reduce((n,name) => n + name.length + 1, start);
  const base = core.malloc(size);
  if (!base) throw Error('Cannot allocate file names');
  try {
    const out = bytes(core.memory,base,size);
    const table = new DataView(out.buffer,base,size);
    let offset = start;
    for (const [i,name] of names.entries()) {
      table.setUint32(i*4,base+offset,true);
      table.setBigUint64(metadata+16*i,BigInt(files[i].size),true);
      table.setBigInt64(metadata+16*i+8,BigInt(Math.floor(files[i].lastModified/1000)),true);
      out.set(name,offset);
      offset += name.length;
      out[offset++] = 0;
    }
    if (!core.web_file_batch(base+start,size-start,base+metadata,names.length))
      throw RangeError('Invalid file batch');
    if (!folder) core.cui_input_file_drop(core.web_context(),base,names.length,x,y);
  } finally { core.free(base); }
}

// Queue canvas file events in input order. Return a picker for use from a user gesture.
export function fileInput(canvas, core, signal, enqueue, options, fields, access) {
  let pending;
  const decoding = new Map();
  async function receive(files,x,y,expected,folder = false) {
    if (signal.aborted || !files.length) return [];
    const {entries,names} = selection(files,folder);
    const target = folder ? undefined : fields.target(x,y);
    if (expected && target?.id !== expected) return [];
    let image;
    if (target?.avatar) {
      const file = files.find(item => /\.(png|jpe?g|bmp|gif|tga)$/i.test(item.name));
      if (!file) return [];
      const ticket = Symbol();
      decoding.set(target.id,ticket);
      try {
        image = await thumbnail(file,target.id);
      } catch (error) {
        if (signal.aborted || decoding.get(target.id) !== ticket) return [];
        throw error;
      } finally {
        if (decoding.get(target.id) === ticket) decoding.delete(target.id);
        else image = undefined;
      }
      if (!image || signal.aborted || fields.target(x,y)?.id !== target.id) return [];
    }
    enqueue(() => {
      if (target && fields.target(x,y)?.id !== target.id) return;
      fields.stage(image);
      drop(core,names,files,x,y,folder);
      access.replace(entries);
    },true);
    options.onFiles?.(files.slice(),x,y);
    return files.slice();
  }
  for (const type of ['dragenter','dragover','dragleave','drop']) {
    canvas.addEventListener(type, event => {
      const transfer = event.dataTransfer;
      if (!transfer?.types.includes('Files')) return;
      event.preventDefault();
      const rect = canvas.getBoundingClientRect();
      const x = event.clientX - rect.left, y = event.clientY - rect.top;
      const over = type === 'dragenter' || type === 'dragover';
      if (over) transfer.dropEffect = 'copy';
      enqueue(() => core.cui_input_file_hover(core.web_context(),+over,x,y));
      if (type === 'drop') {
        receive(Array.from(transfer.files),x,y).catch(error => {
          if (!signal.aborted) options.onFileError?.(error);
        });
      }
    },{signal});
  }
  function pick(folder,x,y,accept = '',expected) {
    if (pending || signal.aborted || !Number.isFinite(x) || !Number.isFinite(y))
      return Promise.reject(Error('File picker unavailable'));
    return new Promise((resolve,reject) => {
      const input = document.createElement('input');
      input.type = 'file';
      input.hidden = true;
      const target = folder ? undefined : fields.target(x,y);
      if (folder) {
        if (!('webkitdirectory' in input)) throw Error('Folder picker unavailable');
        input.webkitdirectory = true;
      }
      input.multiple = folder || !target?.avatar;
      expected ??= target?.id;
      input.accept = accept.split(';').filter(s => /^[a-z0-9]+$/i.test(s)).map(s => '.' + s).join(',');
      function finish(error,files = []) {
        if (pending !== input) return;
        pending = undefined;
        signal.removeEventListener('abort',cancel);
        input.remove();
        if (error) return reject(error);
        resolve(receive(files,x,y,expected,folder));
      }
      const cancel = () => finish();
      input.oncancel = cancel;
      input.onchange = () => finish(null,Array.from(input.files));
      signal.addEventListener('abort',cancel,{once:true});
      pending = input;
      try {
        canvas.after(input);
        input.showPicker();
      } catch (e) { finish(e); }
    });
  }
  return {
    openFiles:(x,y,accept,expected) => pick(false,x,y,accept,expected),
    openFolder:() => pick(true,-1,-1)
  };
}
