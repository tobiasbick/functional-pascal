// [Documentation](../../../../docs/pascal/program-structure/compiler/web-widgets.md)

import assert from 'node:assert/strict';
import {mkdir,mkdtemp,readFile,rm,writeFile} from 'node:fs/promises';
import {join,resolve} from 'node:path';
import {exportsAndErrors} from './file-access.mjs';

// Check file selection, save names and terminal input in a mounted test session.
export async function filesystem({page,role,activate,key,focus,button,status,state}) {
  // Keep the browser's file chooser interception enabled between keystrokes.
  // Re-enabling it on the F4 event can race the native dialog in Chromium.
  let choices = 0;
  page.on('filechooser',() => choices++);
  // Opening a modal hides the tab list. Check the dialog itself after activation.
  const tab = name => activate(role('tab',name));
  const output = role('log','Console');
  assert.equal(await output.textContent(),'Result\nReady');
  await activate(role('textbox','Console command'));
  await focus('Console command');
  await page.keyboard.insertText('echo');
  assert.equal(await output.textContent(),'Result\nReady');
  await key('Enter');
  await status('Submitted echo');
  await key('Control+c');
  await status('Interrupted');
  await key('Control+l');
  await status('Cleared');
  assert.equal(await output.textContent(),'');

  await tab('Browse');
  await status('This folder is empty');
  const supply = async (names,buffer=Buffer.from('abc'),shortcut=false) => {
    if (shortcut) {
      await activate(role('listbox','Documents'));
      await focus('Documents');
    }
    const chooser = page.waitForEvent('filechooser');
    if (shortcut) await key('F4');
    else await activate(button('Choose local files'));
    await (await chooser).setFiles(names.map(name => ({
      name,mimeType:'text/plain',buffer
    })));
  };
  await supply(['alpha.txt','Grün.txt','.hidden.txt','photo.png']);
  const rows = page.getByRole('option');
  await state('alpha.txt','selected','false');
  assert.deepEqual(await rows.allTextContents(),['alpha.txt','Grün.txt']);
  await activate(button('Sort by Name'));
  await state('Sort by Name','description','Descending');
  await page.waitForFunction(() => document.querySelector('[role=option]')?.textContent === 'Grün.txt');
  await activate(role('option','Grün.txt'));
  await state('Grün.txt','selected','true');
  await activate(button('Open Grün.txt'));
  await status('Opened ./Grün.txt');
  await status('Read 3 bytes');
  await supply(['new.txt'],Buffer.from('abc'),true);
  await state('new.txt','selected','false');
  assert.deepEqual(await rows.allTextContents(),['new.txt']);
  await activate(role('listbox','Documents'));
  await focus('Documents');
  await key('Home');
  await key('Enter');
  await status('Opened ./new.txt');

  await tab('Open');
  await state('Choose a document','modal','true');
  assert.equal(await page.getByRole('tab').count(),0);
  await state('Open','disabled','true');
  await activate(role('option','new.txt'));
  await state('new.txt','selected','true');
  await activate(button('Open'));
  await status('Picked ./new.txt');
  await tab('Save as');
  await state('Save document','modal','true');
  await activate(role('textbox','File name'));
  await focus('File name');
  await key('Control+a');
  await page.keyboard.insertText('copy.txt');
  await activate(button('Save'));
  const save = page.getByRole('dialog',{name:'Save file',exact:true});
  const download = async (name,data) => {
    const ready = page.waitForEvent('download');
    await save.getByRole('button',{name:'Download'}).click();
    const file = await ready;
    assert.equal(file.suggestedFilename(),name);
    const actual = await readFile(await file.path());
    assert.equal(actual.length,data.length);
    assert(actual.equals(data),'Downloaded bytes differ from the selected file');
    await status('Download requested');
  };
  await download('copy.txt',Buffer.from('abc'));
  await status('Picked ./copy.txt');
  await tab('Open');
  await state('Choose a document','modal','true');
  await key('Escape');
  await status('Cancelled');

  // Select a real directory. The two files share a basename. Both bytes
  // and the CUI path must follow the chosen folder, including non-ASCII text.
  const directory = await mkdtemp(resolve('picker-'));
  const sample = Buffer.from([0,255,1,128,65,13,10,0]);
  try {
    await mkdir(join(directory,'Grün'));
    await writeFile(join(directory,'copy.txt'),'root');
    await writeFile(join(directory,'Grün','copy.txt'),sample);
    await writeFile(join(directory,'Grün','image.png'),'hidden by filter');
    await writeFile(join(directory,'Grün','.hidden.txt'),'hidden');
    await activate(role('listbox','Documents'));
    await focus('Documents');
    const ready = page.waitForEvent('filechooser');
    await key('Shift+F4');
    const picker = await ready;
    assert.equal(await picker.element().evaluate(input => input.webkitdirectory),true);
    await picker.setFiles(directory);
    await state('Grün','description','Folder');
    assert.deepEqual(await rows.allTextContents(),['Grün','copy.txt']);
    await activate(role('option','Grün'));
    await activate(button('Open Grün'));
    await page.waitForFunction(() => document.querySelectorAll('[role=option]').length === 1);
    assert.deepEqual(await rows.allTextContents(),['copy.txt']);
    await activate(role('option','copy.txt'));
    await activate(button('Open copy.txt'));
    await status('Opened ./Grün/copy.txt');
    await status('Read 8 bytes');
    await activate(button('Parent folder'));
    await state('Grün','description','Folder');
    await tab('Save as');
    await activate(button('Save'));
    await download('output.txt',sample);
  } finally { await rm(directory,{recursive:true,force:true}); }
  await exportsAndErrors({page,activate,button,role,key,focus,status,state,tab,supply,sample,save,download});
  assert.equal(choices,6);
}
