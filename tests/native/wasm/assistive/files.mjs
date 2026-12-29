// [Documentation](../../../../docs/pascal/program-structure/compiler/web-assistive.md)

import assert from 'node:assert/strict';
import {execFileSync} from 'node:child_process';
import {mkdirSync,mkdtempSync,readFileSync,rmSync,writeFileSync} from 'node:fs';
import {setTimeout as delay} from 'node:timers/promises';

async function activeWindow(matches) {
  const end = performance.now() + 7000;
  for (;;) {
    let active;
    try {
      active = execFileSync('xdotool',['getactivewindow','getwindowname'],{encoding:'utf8',stdio:'pipe'}).trim();
    } catch (error) {
      // The window manager can report no active window while creating the picker.
      if (error.status !== 1) throw error;
    }
    if (active && matches(active)) return;
    if (performance.now() > end) throw Error('Missing test dialog');
    await delay(50);
  }
}

// Use only the private X clipboard. Wait for the GTK picker before pasting
// a path from the test tmpfs. Orca can intercept typed path characters.
async function picker(page,key,file,save) {
  const title = save ? /^(Warning: this site can see edits you make|Save File|Save As)$/i :
    /^(Open Files|File Upload(?: - (?:Nightly|Firefox))?)$/;
  if (file) await page.evaluate(path => navigator.clipboard.writeText(path),file);
  // Xvfb uses keycode 70 for F4. xdotool can include Alt for the F4 keysym.
  key(save ? 'Return' : '70');
  await activeWindow(name => title.test(name));
  // Let GTK focus the location field and finish looking up the pasted name.
  await delay(280);
  if (!file) {
    key('Escape');
    await page.locator('input[type=file]').waitFor({state:'detached'});
    return;
  }
  key('ctrl+l');
  await delay(120);
  key('ctrl+a');
  key('ctrl+v');
  await delay(420);
  key(save ? 'alt+s' : 'alt+o');
}

async function browse({mount,activate,focus,hear}) {
  await mount('filesystem');
  await activate('tab','Browse');
  await hear(() => activate('listbox','Documents'),['Documents'],'Documents',true);
  await focus('Documents');
}

// Confirm only the fresh test directory. Both the system picker and the
// browser must identify it, and the final button must have actual focus.
async function selectFolder(page,{hear,key},name) {
  const host = new URL(page.url()).host;
  assert.match(host,/^127\.0\.0\.1:[0-9]+$/);
  await hear(async () => {
    key('shift+70');
    await activeWindow(title => /^Select Folder to Upload( - (Nightly|Firefox))?$/.test(title));
    await delay(450);
    key('alt+Home');
    await delay(400);
    key('Home');
  },[name],name,true);
  key('Tab');
  await hear(() => key('Tab'),['Cancel'],'Cancel button');
  await hear(() => key('Tab'),['Upload'],'Upload button');
  await hear(() => key('Return'),['upload all files from',name,'Cancel'],'Cancel button');
  // Firefox initially disables Upload. Leave the confirmation visible
  // until the browser has enabled keyboard navigation to that button.
  await delay(1500);
  await activeWindow(title => title === host+' - Google Chrome for Testing' || /^(Nightly|Firefox)$/.test(title));
  await hear(() => key('Tab'),['Upload'],'Upload button');
  key('Return');
  await page.waitForFunction(() => document.hasFocus());
}

// The nested file has the same name as a file at the root.
async function folder(page,actions) {
  const {hear,notice,key} = actions;
  await browse(actions);
  // Sort ahead of Downloads, which a previous export can create.
  const source = mkdtempSync('/tmp/home/A-files-');
  mkdirSync(source+'/Notes');
  writeFileSync(source+'/Notes/report.txt',Buffer.from([0,5,128]));
  writeFileSync(source+'/report.txt','root');
  await selectFolder(page,actions,source.split('/').at(-1));
  const rows = page.getByRole('option');
  await rows.filter({hasText:'Notes'}).waitFor({state:'attached'});
  assert.deepEqual(await rows.allTextContents(),['Notes','report.txt']);
  await hear(() => key('Home'),['Notes','Folder'],'Notes');
  await hear(() => key('Return'),['Documents','1 item'],'Documents');
  assert.deepEqual(await rows.allTextContents(),['report.txt']);
  await hear(() => key('Home'),['report.txt'],'report.txt');
  await notice(() => key('Return'),'Read 3 bytes');
  await page.getByText('Opened ./Notes/report.txt',{exact:true}).waitFor({state:'attached'});
  // Remove only this generated fixture before the next browser starts.
  rmSync(source,{recursive:true});
}

// Read bytes through the file list and exercise the real browser export.
// The picker writes on Chromium. Firefox supplies a download receipt.
export async function files(page,actions) {
  const {activate,hear,notice,key} = actions;
  await browse(actions);
  const source = mkdtempSync('/tmp/read-')+'/report.txt';
  const bytes = Buffer.from([0,2,254,123]);
  writeFileSync(source,bytes);
  await picker(page,key,source,false);
  await page.getByRole('option',{name:'report.txt'}).waitFor({state:'attached'});
  // Cancel a second native choice. The original file must remain readable.
  await page.waitForFunction(() => document.hasFocus());
  await picker(page,key,undefined,false);
  await page.waitForFunction(() => document.hasFocus());
  await hear(() => key('Home'),['report.txt'],'report.txt');
  await notice(() => key('Return'),'Read 4 bytes');
  await page.getByText('Read 4 bytes',{exact:true}).waitFor({state:'attached'});

  const native = await page.evaluate(() => typeof showSaveFilePicker === 'function');
  const first = native ? 'Save as' : 'Download';
  async function prompt() {
    await activate('tab','Save as');
    await hear(() => activate('button','Save'),['Save file','output.txt',first],first,true);
    await page.getByRole('dialog',{name:'Save file'}).waitFor();
  }
  await prompt();
  if (native) await hear(() => key('Tab'),['Download'],'Download');
  await hear(() => key('Tab'),['Cancel'],'Cancel');
  await hear(() => key('shift+Tab'),['Download'],'Download');
  await notice(() => key('Escape'),'Export cancelled');
  await page.getByText('Export cancelled',{exact:true}).waitFor({state:'attached'});
  await prompt();
  if (native) {
    const file = mkdtempSync('/tmp/export-')+'/bytes.txt';
    await notice(() => picker(page,key,file,true),'File saved');
    await page.getByText('File saved',{exact:true}).waitFor({state:'attached'});
    assert.deepEqual(readFileSync(file),bytes);
  } else {
    const ready = page.waitForEvent('download');
    await notice(() => key('Return'),'Download requested');
    const download = await ready;
    assert.equal(download.suggestedFilename(),'output.txt');
    assert.deepEqual(readFileSync(await download.path()),bytes);
    await page.getByText('Download requested',{exact:true}).waitFor({state:'attached'});
  }
  await folder(page,actions);
}
