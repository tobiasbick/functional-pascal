// [Documentation](../../../../docs/pascal/program-structure/compiler/web-widgets.md)

import assert from 'node:assert/strict';
import {compare,nativeFrames} from './pixels.mjs';
import {editors} from './editors.mjs';
import {specialized} from './specialized.mjs';
import {plots} from './plots.mjs';
import {devtools} from './devtools.mjs';
import {inspection} from './inspection.mjs';
import {workbench} from './workbench.mjs';
import {schedule} from './schedule.mjs';
import {filesystem} from './filesystem.mjs';
import {filePermissions} from './file-permissions.mjs';
import {alertUpdates} from './assistive.mjs';
import {sharing} from './sharing.mjs';
import {drawingtools} from './drawingtools.mjs';
import {guides} from './guides.mjs';
import {formfields} from './formfields.mjs';
import {appointments} from './appointments.mjs';
import {commands} from './commands.mjs';
import {virtualedit} from './virtualedit.mjs';
import {details} from './details.mjs';
import {reader} from './reader.mjs';

// Each name identifies one self-contained FPAS program and its browser trace.
export const cases = {
  editors, virtualedit, formfields, appointments, commands, details, reader,
  specialized, guides, plots, schedule, devtools, inspection, workbench,
  filesystem, sharing, drawingtools
};

// Start an isolated page per trace, with a private clipboard and the requested
// presenter. Only the file browser test enables the local picker.
async function exercise(browser,port,scale,renderer,name,trace,firstFrames) {
  const viewport = name === 'editors' ? {width:640,height:820} : {width:720,height:900};
  const page = await browser.newPage({viewport,deviceScaleFactor:scale,
    reducedMotion:scale === 1 ? 'no-preference' : 'reduce'});
  page.setDefaultTimeout(4500);
  const errors = [];
  page.on('pageerror',error => errors.push(error.message));
  try {
    await page.goto('http://127.0.0.1:' + port + '/');
    if (name === 'filesystem' && scale === 1 && renderer === 'software') {
      await filePermissions(page);
      await alertUpdates(page);
    }
    const frame = await page.evaluateHandle(async ({name,renderer}) => {
      const {mount} = await import('./host.mjs');
      const clipboard = {
        writeText:async text => { window.copied = text; },
        readText:async () => window.copied || ''
      };
      window.testClipboard = clipboard;
      window.app = await mount(document.querySelector('canvas'),name+'.wasm',{
        renderer,clipboard,browse:name === 'filesystem',fileAccess:name === 'filesystem'
      });
      // Capture the first presentation before timers, input or animation can
      // advance the model. The same content must reach either presenter.
      await new Promise(resolve => requestAnimationFrame(resolve));
      if (app.frames !== 1) throw Error('Missing first frame');
      const canvas = document.querySelector('canvas');
      const copy = document.createElement('canvas');
      copy.width = canvas.width;
      copy.height = canvas.height;
      const ctx = copy.getContext('2d');
      ctx.drawImage(canvas,0,0);
      const rgba = ctx.getImageData(0,0,copy.width,copy.height).data;
      if (!rgba.some((value,i) => value !== rgba[i%4])) throw Error('Empty first frame');
      return copy;
    },{name,renderer});
    if (renderer === 'software') {
      const expected = nativeFrames[name]?.[scale-1];
      assert(expected,'Missing native frame for '+name+' at '+scale+'x');
      firstFrames.set(name,await compare(page,null,expected,frame));
    } else {
      assert(firstFrames.has(name));
      await compare(page,firstFrames.get(name),null,frame);
      firstFrames.delete(name);
    }
    await frame.dispose();
    // The IME textarea carries the active label too. Search the control tree
    // for the widget and check the actual input separately with focus().
    const root = page.locator('textarea + div');
    const role = (kind,name) => root.getByRole(kind,{name,exact:true});
    const activate = locator => locator.evaluate(node => node.click());
    const expect = selector => page.waitForSelector(selector,{state:'attached'});
    const settle = () => page.waitForFunction(() => app.frames > 0 && app.idle && !app.closed);
    const tick = () => page.evaluate(() => new Promise(resolve =>
      requestAnimationFrame(() => requestAnimationFrame(() => resolve()))));
    async function key(code) { await page.keyboard.press(code); await tick(); }
    async function type(text) { await page.keyboard.insertText(text); await tick(); }
    const focus = name => expect('textarea[aria-label="' + name + '"]');
    async function tab(name) {
      await activate(role('tab',name));
      await expect('[role=tab][aria-selected=true][aria-label="' + name + '"]');
    }
    const button = name => role('button',name);
    const status = text => page.getByText(text,{exact:true}).first().waitFor({state:'attached'});
    const state = (name,kind,value) => expect('[aria-label="'+name+'"][aria-'+kind+'="'+value+'"]');

    assert.equal(await page.evaluate(() => app.renderer),renderer);
    await trace({page,role,activate,expect,settle,tick,key,type,focus,tab,button,status,state});
    await page.evaluate(() => app.close());
    assert.deepEqual(errors,[]);
  } catch (error) {
    throw new Error([name,renderer,scale+'x',...errors].join(' '),{cause:error});
  } finally { await page.close(); }
}

// Check each fixture on the given browser and local server at this scale.
// Share firstFrames with the next presenter at the same scale.
export async function runCases(browser,port,scale,renderer,firstFrames) {
  for (const [name,trace] of Object.entries(cases))
    await exercise(browser,port,scale,renderer,name,trace,firstFrames);
}
