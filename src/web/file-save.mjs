// [Documentation](../../docs/pascal/std/ui/gui/browser-files.md)

// Commit only after the user chose a destination. Abort an unfinished stream
// on shutdown or failure, including a stream returned after the session closed.
async function write(name,data,signal) {
  const handle = await window.showSaveFilePicker({suggestedName:name});
  signal.throwIfAborted();
  const stream = await handle.createWritable();
  let stopping;
  const abort = () => { stopping ??= stream.abort().catch(() => {}); };
  signal.addEventListener('abort',abort,{once:true});
  try {
    signal.throwIfAborted();
    await stream.write(data);
    signal.throwIfAborted();
    await stream.close();
    return 'saved';
  } catch (error) {
    abort();
    await stopping;
    throw error;
  } finally { signal.removeEventListener('abort',abort); }
}

let nextDialog = 0;

// A download has no completion receipt. Revoke the URL after the browser
// takes the link, even when the application closes immediately afterwards.
function download(dialog,name,data) {
  const link = document.createElement('a');
  const url = URL.createObjectURL(new Blob([data],{type:'application/octet-stream'}));
  try {
    link.download = name;
    link.href = url;
    link.hidden = true;
    dialog.append(link);
    link.click();
    return 'download';
  } finally {
    link.remove();
    setTimeout(() => URL.revokeObjectURL(url),1000);
  }
}

// Ask for a fresh gesture after the FPAS frame. Offer a download everywhere,
// and an explicit file write only when the browser supports the picker.
export function saveFile(canvas,name,data,signal) {
  return new Promise((resolve,reject) => {
    signal.throwIfAborted();
    const dialog = document.createElement('dialog');
    dialog.setAttribute('aria-label','Save file');
    dialog.style.cssText = 'font:menu;max-width:min(28rem,80vw);border:1px solid;border-radius:8px;padding:1.25rem';
    const title = document.createElement('strong');
    title.textContent = 'Save file';
    const label = document.createElement('p');
    label.id = 'fpas-save-name-' + ++nextDialog;
    label.textContent = name;
    dialog.setAttribute('aria-describedby',label.id);
    label.dir = 'auto';
    label.style.overflowWrap = 'anywhere';
    dialog.append(title,label);
    function close() {
      signal.removeEventListener('abort',cancel);
      dialog.close();
      dialog.remove();
    }
    function cancel() { close(); resolve('cancelled'); }
    function button(text,run) {
      const control = document.createElement('button');
      control.type = 'button';
      control.textContent = text;
      control.style.cssText = 'font:inherit;margin:0.25rem;padding:0.4rem 0.8rem';
      control.onclick = () => {
        try { resolve(run()); }
        catch (error) { reject(error); }
        finally { close(); }
      };
      dialog.append(control);
    }
    if (typeof window.showSaveFilePicker === 'function')
      button('Save as…',() => write(name,data,signal));
    button('Download',() => download(dialog,name,data));
    button('Cancel',() => 'cancelled');
    dialog.oncancel = cancel;
    signal.addEventListener('abort',cancel,{once:true});
    try {
      canvas.after(dialog);
      dialog.showModal();
    } catch (error) { close(); reject(error); }
  });
}
