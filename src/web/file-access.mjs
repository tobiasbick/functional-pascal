// [Documentation](../../docs/pascal/std/ui/gui/browser-files.md)

import {bytes} from './core.mjs';
import {saveFile} from './file-save.mjs';

const decoder = new TextDecoder('utf-8',{fatal:true,ignoreBOM:true});
const limit = 4 * 1024 * 1024;
const waiting = -1, saved = -2, download = -3, cancelled = -4, denied = -5;
const unavailable = -6, invalid = -7, tooLarge = -8, failed = -9;

// Resolve a CUI path against the current selection. Never pass it to the OS.
function relative(path) {
  const name = path.replace(/^(?:\.\/|\/)/,'');
  if (/[\\\0]/.test(name) || name.split('/').some(part => !part || part === '.' || part === '..')) return;
  return name;
}

// Give one mounted UI access to its last explicit selection when fileAccess is true.
// Copy each borrowed WASM span synchronously. A completed request wakes one frame.
export function fileAccess(core,canvas,signal,request,options) {
  let files = new Map(), pending;
  const enabled = options.fileAccess === true;

  function finish(task,code,data) {
    if (signal.aborted || task !== pending || task.code !== waiting) return;
    task.reader = undefined;
    task.code = code;
    task.data = data;
    request();
  }
  function error(task,cause) {
    const code = cause?.name === 'AbortError' ? cancelled :
      ['NotAllowedError','SecurityError'].includes(cause?.name) ? denied :
      cause?.name === 'NotFoundError' ? unavailable : failed;
    finish(task,code);
  }
  function replace(selection) {
    if (!enabled) return;
    files = selection;
    if (pending?.read) {
      // Revoke both a running read and any bytes that have not yet been claimed.
      const reader = pending.reader;
      pending = {code:unavailable};
      reader?.abort();
      request();
    }
  }
  signal.addEventListener('abort',() => {
    const reader = pending?.reader;
    pending = undefined;
    files.clear();
    reader?.abort();
  },{once:true});

  function read(task,name) {
    const file = files.get(name);
    if (!file) return finish(task,unavailable);
    if (file.size > limit) return finish(task,tooLarge);
    const reader = task.reader = new FileReader();
    reader.onload = () => {
      if (reader.result.byteLength !== file.size) return finish(task,failed);
      finish(task,file.size,new Uint8Array(reader.result));
    };
    reader.onerror = () => error(task,reader.error);
    reader.onabort = () => finish(task,cancelled);
    reader.readAsArrayBuffer(file);
  }

  return {replace,imports:{
    // Accept one name and an optional byte buffer. Keep the slot until the UI takes the reply.
    cui_web_file_start(save,pointer,length,source,count) {
      if (pending || signal.aborted) return 0;
      const task = pending = {code:waiting,read:!save};
      try {
        if (!enabled) finish(task,denied);
        else if (count < 0 || count > limit) finish(task,tooLarge);
        else if (length <= 0 || length > 1023) finish(task,invalid);
        else {
          const name = relative(decoder.decode(bytes(core.memory,pointer,length)));
          if (!name) finish(task,invalid);
          else if (!save) read(task,name);
          else {
            const data = bytes(core.memory,source,count).slice();
            saveFile(canvas,name.split('/').at(-1),data,signal).then(
              result => finish(task,result === 'saved' ? saved : result === 'download' ? download : cancelled),
              cause => error(task,cause));
          }
        }
      } catch (cause) { error(task,cause); }
      return 1;
    },
    // Query a positive size, then copy once into a buffer of exactly that size.
    // The first query consumes an empty file or a status without a payload.
    cui_web_file_receive(pointer,capacity) {
      if (!pending || pending.code === waiting) return waiting;
      const {code,data} = pending;
      if (code > 0) {
        if (!pointer && !capacity) return code;
        if (!pointer || code !== capacity) return failed;
        bytes(core.memory,pointer,capacity).set(data);
      }
      pending = undefined;
      return code;
    }
  }};
}
