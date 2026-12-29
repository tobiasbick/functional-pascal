// [Documentation](../../../../docs/pascal/std/ui/gui/browser-files.md)

import assert from 'node:assert/strict';

// Check native stream completion, failures and cancellation after loading
// sample through the FPAS session. No test can write outside browser storage.
export async function exportsAndErrors({page,activate,button,role,key,focus,status,state,tab,supply,sample,save,download}) {
  async function prompt(name) {
    await tab('Save as');
    await state('Save document','modal','true');
    if (name) {
      await activate(role('textbox','File name'));
      await focus('File name');
      await key('Control+a');
      await page.keyboard.insertText(name);
    }
    await activate(button('Save'));
  }
  await prompt('../escape.txt');
  await status('Invalid path');
  assert.equal(await save.count(),0);

  await prompt();
  await save.waitFor();
  await page.getByRole('dialog',{name:'Save file'}).getByText('output.txt',{exact:true}).waitFor();
  assert.equal(await save.evaluate(node => document.getElementById(node.getAttribute('aria-describedby'))?.textContent),'output.txt');
  await page.keyboard.press('Escape');
  await status('Export cancelled');
  assert.equal(await save.count(),0);

  // Substitute only the destination picker. The OPFS handle, writable
  // stream and verified file all belong to this isolated browser context.
  await page.evaluate(async () => {
    window.testRoot = await navigator.storage.getDirectory();
    window.showSaveFilePicker = ({suggestedName}) => {
      if (!navigator.userActivation.isActive) throw Error('Missing user activation');
      return testRoot.getFileHandle(suggestedName,{create:true});
    };
  });
  const saveAs = save.getByRole('button',{name:'Save as…'});
  await prompt('Grün.txt');
  await saveAs.click();
  await status('File saved');
  const stored = await page.evaluate(async () => {
    const handle = await testRoot.getFileHandle('Grün.txt');
    return [...new Uint8Array(await (await handle.getFile()).arrayBuffer())];
  });
  assert.deepEqual(stored,[...sample]);

  await page.evaluate(() => {
    window.showSaveFilePicker = async () => { throw new DOMException('Denied','NotAllowedError'); };
  });
  await prompt();
  await saveAs.click();
  await status('Permission denied');
  await page.evaluate(() => {
    window.showSaveFilePicker = async () => { throw new DOMException('Cancel','AbortError'); };
  });
  await prompt();
  await saveAs.click();
  await status('Export cancelled');

  // A failure before close must abort the writer exactly once.
  await page.evaluate(() => {
    window.calls = [];
    window.showSaveFilePicker = async () => ({createWritable:async () => ({
      async write() { calls.push('write'); throw Error('Full'); },
      async abort() { calls.push('abort'); },
      async close() { calls.push('close'); }
    })});
  });
  await prompt();
  await saveAs.click();
  await status('File error');
  assert.deepEqual(await page.evaluate(() => calls),['write','abort']);

  async function open(name) {
    await activate(role('option',name));
    await activate(button('Open '+name));
  }
  await supply(['empty.txt'],Buffer.alloc(0));
  await open('empty.txt');
  await status('Read 0 bytes');
  await prompt();
  await download('output.txt',Buffer.alloc(0));

  // Generate large inputs in the browser so they never cross the driver protocol.
  async function large(count) {
    await page.evaluate(count => {
      const bytes = new Uint8Array(count);
      for (let i=0;i<count;i++) bytes[i] = i % 251;
      const dataTransfer = new DataTransfer();
      dataTransfer.items.add(new File([bytes],count+'.txt'));
      document.querySelector('canvas').dispatchEvent(new DragEvent('drop',{dataTransfer,cancelable:true}));
    },count);
    // Wait for this batch to replace the preceding row before activating it.
    const name = count+'.txt';
    await state(name,'selected','false');
    await open(name);
  }
  if (await page.evaluate(() => devicePixelRatio === 1 && app.renderer === 'software')) {
    // Repeated reads must leave room for the previous model until commit.
    // Grow the files, include the exact limit and check every exported byte.
    const expected = Buffer.alloc(4194304);
    for (let i=0;i<expected.length;i++) expected[i] = i % 251;
    for (const count of [100000,500000,1500000,3100000,3300000,3500000,3900000,4194303,4194304]) {
      await large(count);
      await status('Read '+count+' bytes');
      await prompt();
      await download('output.txt',expected.subarray(0,count));
    }
  }
  await large(4194305);
  await status('File too large');
  await page.evaluate(() => {
    window.startRead = FileReader.prototype.readAsArrayBuffer;
    FileReader.prototype.readAsArrayBuffer = function() { window.deferred = this; };
  });
  await supply(['pending.txt']);
  await open('pending.txt');
  await page.waitForFunction(() => window.deferred);
  await supply(['replacement.txt']);
  await status('File unavailable');
  await page.evaluate(() => {
    FileReader.prototype.readAsArrayBuffer = startRead;
    // The superseded callback must not publish bytes into the next selection.
    startRead.call(deferred,new File(['old'],'pending.txt'));
  });
  await open('replacement.txt');
  await status('Read 3 bytes');
  await page.evaluate(() => {
    window.calls = [];
    window.showSaveFilePicker = async () => ({createWritable:async () => ({
      write() { calls.push('write'); return new Promise(resolve => { window.complete = resolve; }); },
      async abort() { calls.push('abort'); },
      async close() { calls.push('close'); }
    })});
  });
  await prompt();
  await saveAs.click();
  await page.waitForFunction(() => window.complete);
  await page.evaluate(() => { app.close(); complete(); });
  assert.deepEqual(await page.evaluate(() => calls),['write','abort']);
  assert.equal(await page.locator('dialog,input[type=file],textarea').count(),0);
}
