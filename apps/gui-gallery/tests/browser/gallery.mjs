// [Documentation](../../docs/verification.md#browser)

import assert from 'node:assert/strict';
import {chromium, firefox} from 'playwright';

const engine = process.argv[2] ?? 'chromium';
const scale = Number(process.argv[4] ?? 1);
assert.ok(['chrome', 'chromium', 'firefox'].includes(engine));
assert.ok(Number.isFinite(scale) && scale > 0);
const browser = await (engine === 'firefox' ? firefox : chromium).launch(
  engine === 'chrome' ? {channel: 'chrome'} : {}
);
const desktop = {width: 1240, height: 820};
const url = process.argv[3] ?? 'http://127.0.0.1:8080/';
const page = await browser.newPage({viewport: desktop, deviceScaleFactor: scale});
const errors = [];
page.on('pageerror', error => errors.push(error.message));
page.on('response', response => {
  if (response.status() >= 400) errors.push(response.url() + ' ' + response.status());
});
page.setDefaultTimeout(20000);

const control = (role, name) => page.getByRole(role, {name, exact: true}).first();
// Exercise the accessible actions that the browser host exposes for the canvas.
const activate = (role, name) => control(role, name).evaluate(node => node.click());
const wait = selector => page.locator(selector).first().waitFor({state: 'attached'});

async function select(name) {
  await activate('link', name);
  await page.waitForFunction(title => Array.from(
    document.querySelectorAll('[role=link][aria-current=page]')
  ).some(link => link.getAttribute('aria-label') === title), name);
  assert.equal(await page.locator('output').textContent(), '');
}

async function checkPlayback(name) {
  const slider = control('slider', name);
  const position = await slider.getAttribute('aria-valuenow');
  await activate('button', 'Play');
  await page.waitForFunction(({name, position}) => Array.from(
    document.querySelectorAll('[role=slider][aria-valuenow]')
  ).some(item => item.getAttribute('aria-label') === name &&
    item.getAttribute('aria-valuenow') !== position), {name, position});
}

async function checkFiles() {
  const pick = page.waitForEvent('filechooser');
  await activate('button', 'Choose local files');
  await (await pick).setFiles([
    {name: 'résumé.txt', mimeType: 'text/plain', buffer: Buffer.from('local')},
    {name: '.private', mimeType: 'text/plain', buffer: Buffer.from('hidden')}
  ]);
  await control('option', 'résumé.txt').waitFor({state: 'attached'});
  await activate('textbox', 'shell command');
  await wait('textarea[aria-label="shell command"]');
  await page.keyboard.insertText('ls');
  await page.keyboard.press('Enter');
  const log = control('log', 'shell');
  await log.filter({hasText: 'résumé.txt'}).waitFor({state: 'attached'});
  assert.doesNotMatch(await log.textContent(), /\.private/);
}

async function compact() {
  await page.setViewportSize({width: 759, height: 640});
  await control('button', 'Components').waitFor({state: 'attached'});
  await activate('button', 'Components');
  await activate('link', 'Overview');
  await control('button', 'Browse components').waitFor({state: 'attached'});
  await page.setViewportSize({width: 760, height: 640});
  await wait('[role=link][aria-label=Overview][aria-current=page]');
  await page.setViewportSize(desktop);
}

// Firefox emulates a touch-only device when hasTouch is set. Keep the desktop mouse test separate.
async function touchDrawer() {
  const phone = await browser.newPage({
    viewport: {width: 390, height: 844}, deviceScaleFactor: scale, hasTouch: true
  });
  phone.setDefaultTimeout(20000);
  phone.on('pageerror', error => errors.push(error.message));
  const idle = () => phone.waitForFunction(async () => {
    const {gallery} = await import('./gallery.mjs');
    return gallery && !gallery.closed && gallery.frames >= 2 && gallery.idle;
  });
  try {
    await phone.goto(url);
    await idle();
    await phone.touchscreen.tap(36, 29);
    await phone.getByRole('link', {name: 'Overview', exact: true}).waitFor({state: 'attached'});
    await idle();
    if (engine === 'firefox') {
      await phone.touchscreen.tap(82, 164);
      await phone.getByRole('button', {name: 'Save changes', exact: true}).first().waitFor({state: 'attached'});
    } else {
      // Chromium exposes multi-step gestures through its debugging protocol.
      const session = await phone.context().newCDPSession(phone);
      const send = (type, y) => session.send('Input.dispatchTouchEvent', {
        type, touchPoints: y === undefined ? [] : [{x: 206, y}]
      });
      for (let swipe = 0; swipe < 2; swipe++) {
        await send('touchStart', 653);
        for (let y = 635; y > 180; y -= 42) await send('touchMove', y);
        await send('touchEnd');
        await idle();
      }
      await session.detach();
      // Files is below the fold until the drawer reaches its end.
      await phone.touchscreen.tap(82, 374);
      await phone.getByRole('button', {name: 'Choose local folder', exact: true}).first().waitFor({state: 'attached'});
    }
    await phone.getByRole('link', {name: 'Overview', exact: true}).waitFor({state: 'detached'});
    assert.equal(await phone.locator('output').textContent(), '');
  } finally {
    await phone.close();
  }
}

try {
  await page.goto(url);
  await page.waitForFunction(async () => {
    const {gallery} = await import('./gallery.mjs');
    return !gallery || gallery.closed || gallery.frames >= 2 && gallery.idle;
  });
  assert.equal(await page.locator('output').textContent(), '');
  await wait('[role=link][aria-label=Overview][aria-current=page]');
  const names = await page.locator('[role=link]').evaluateAll(nodes =>
    nodes.map(node => node.getAttribute('aria-label')));
  assert.equal(new Set(names).size, 34);
  assert.equal(names[0], 'Overview');
  assert.equal(names.at(-1), 'Editing tools');

  const surface = await page.locator('canvas').evaluate(canvas => {
    const data = canvas.getContext('2d').getImageData(0, 0, canvas.width, canvas.height).data;
    return {width: canvas.width, height: canvas.height, colors: new Set(new Uint32Array(data.buffer)).size};
  });
  assert.equal(surface.width, Math.round(desktop.width * scale));
  assert.equal(surface.height, Math.round(desktop.height * scale));
  assert.ok(surface.colors > 100);

  await page.mouse.click(100, 150);
  await wait('[role=link][aria-label=Buttons][aria-current=page]');
  await page.keyboard.press('Control+j');
  await wait('[role=radio][aria-label=Dark][aria-checked=true]');
  await page.keyboard.press('Control+k');
  await wait('[role=listbox][aria-label=Commands]');
  await page.keyboard.press('Escape');
  await control('listbox', 'Commands').waitFor({state: 'detached'});

  for (const name of names.slice(2)) {
    await select(name);
    if (name === 'Actions') {
      await activate('button', 'Save changes');
      await wait('button[aria-label=Saved]');
      await wait('button[aria-label="Save changes"]:enabled');
    }
    if (name === 'Data grid') await wait('[role=grid][aria-label=people] [role=gridcell]');
    if (name === 'Files') await checkFiles();
    if (name === 'Voice') await checkPlayback('Position');
    if (name === 'App chrome') {
      for (const label of ['Maximize window', '4 threads', 'Paste text']) {
        assert.ok(await control('button', label).isDisabled(), label);
      }
    }
    if (name === 'Editing tools') await checkPlayback('Playhead');
  }

  await compact();
  await page.waitForFunction(async () => (await import('./gallery.mjs')).gallery.idle);
  assert.equal(await page.locator('output').textContent(), '');
  const stats = await page.evaluate(async () => {
    const {gallery} = await import('./gallery.mjs');
    const {closed, frames, peakMemoryBytes} = gallery;
    gallery.close();
    return {closed, frames, peakMemoryBytes, released: gallery.memoryBytes === 0};
  });
  assert.equal(stats.closed, false);
  assert.ok(stats.released);
  await touchDrawer();
  assert.deepEqual(errors, []);
  console.log(engine, 'scale', scale, names.length, 'pages', stats.frames, 'frames', stats.peakMemoryBytes, 'peak bytes');
} catch (error) {
  console.error('Current page', await page.locator('[role=link][aria-current=page]').evaluateAll(
    links => links.map(link => link.getAttribute('aria-label'))
  ));
  console.error(await page.locator('output').allTextContents(), errors);
  throw error;
} finally {
  await browser.close();
}
