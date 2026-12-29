// [Documentation](../../../../docs/pascal/std/ui/gui/browser-files.md)

import assert from 'node:assert/strict';

// Check opt-in, atomic replacement and byte bounds before mounting a UI.
// Supply deterministic file lists for names a local file system cannot create.
export async function filePermissions(page) {
  const result = await page.evaluate(async () => {
    const {fileAccess} = await import('./file-access.mjs');
    const {fileInput} = await import('./files.mjs');
    const controller = new AbortController();
    const canvas = document.querySelector('canvas');
    const memory = new WebAssembly.Memory({initial:2});
    const core = {memory};
    let wake = 0;
    const mount = options => fileAccess(core,canvas,controller.signal,() => wake++,options);
    const disabled = mount({}), allowed = mount({fileAccess:true});
    const file = new File(['secret'],'file.txt');
    const start = (host,path,save=0,count=0) => {
      const encoded = new TextEncoder().encode(path);
      new Uint8Array(memory.buffer,32,encoded.length).set(encoded);
      return host.imports.cui_web_file_start(save,32,encoded.length,4096,count);
    };
    const take = (host,ptr=0,count=0) => host.imports.cui_web_file_receive(ptr,count);
    const check = (host,name,save,count) => {
      if (!start(host,name,save,count)) throw Error('Unexpected busy slot');
      return take(host);
    };
    disabled.replace(new Map([[file.name,file]]));
    const permissions = [check(disabled,'file.txt'),check(disabled,'output.txt',1)];
    const paths = ['.','..','./../file.txt','a//file.txt','/./file.txt','x\\file.txt','ok\0bad','//host','x'.repeat(1024)];
    const invalid = paths.map(name => check(allowed,name));
    const limit = check(allowed,'output.txt',1,4194305);
    const missing = check(allowed,'file.txt');

    // One session cannot see another's selected files. Do not retain bytes
    // when a later selection supersedes an unclaimed result.
    allowed.replace(new Map([[file.name,file]]));
    const read = async () => {
      const initial = wake;
      if (!start(allowed,'./file.txt')) throw Error('Expected to start a read');
      const busy = start(allowed,'file.txt');
      const pending = take(allowed);
      for (let i=0;i<500 && wake === initial;i++)
        await new Promise(resolve => setTimeout(resolve,5));
      if (wake === initial) throw Error('Read did not signal completion');
      return [busy,pending,take(allowed)];
    };
    const first = await read();
    const small = take(allowed,2048,5);
    const bytes = new Uint8Array(memory.buffer,2048,6);
    if (bytes.some(Boolean)) throw Error('Short destination modified');
    const size = take(allowed,2048,6);
    const text = new TextDecoder().decode(bytes);
    const empty = take(allowed);
    await read();
    allowed.replace(new Map());
    const stale = take(allowed);

    const queue = [];
    const picker = fileInput(canvas,core,controller.signal,fn => queue.push(fn),{},
      {target() {}},allowed);
    const original = HTMLInputElement.prototype.showPicker;
    const counts = [];
    try {
      const bad = [['top/../a'],['top/a','top/a'],['top/a','other/b'],['top/a','top/a/b'],
        ['top/a/b','top/a'],['top/a/./b'],['top//a'],['top/'+ 'ü'.repeat(511)],
        Array.from({length:1025},(_,i) => 'top/f'+i),
        Array.from({length:67},(_,i) => 'top/'+i+'x'.repeat(990))];
      for (const names of bad) {
        HTMLInputElement.prototype.showPicker = function() {
          const files = names.map(path => {
            const item = new File([],path.split('/').at(-1));
            Object.defineProperty(item,'webkitRelativePath',{value:path});
            return item;
          });
          Object.defineProperty(this,'files',{value:files});
          this.dispatchEvent(new Event('change'));
        };
        try { await picker.openFolder(); throw Error('Invalid folder accepted'); }
        catch (e) { counts.push(e.name); }
      }
      HTMLInputElement.prototype.showPicker = () => {};
      const open = picker.openFolder();
      await picker.openFiles(0,0).then(() => { throw Error('Two pickers'); },() => {});
      controller.abort();
      if ((await open).length || document.querySelector('input[type=file]')) throw Error('Picker retained');
    } finally { HTMLInputElement.prototype.showPicker = original; }

    return {permissions,invalid,limit,missing,first,small,size,text,empty,stale,counts,
      queued:queue.length,closed:start(allowed,'file.txt')};
  });
  assert.deepEqual(result,{
    permissions:[-5,-5],invalid:Array(9).fill(-7),limit:-8,missing:-6,first:[0,-1,6],small:-9,
    size:6,text:'secret',empty:-1,stale:-6,counts:Array(10).fill('RangeError'),queued:0,closed:0
  });
}
