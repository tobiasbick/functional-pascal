// [Documentation](../../../docs/pascal/program-structure/compiler/web.md)

import assert from 'node:assert/strict';

// Check the same proposals as the native Collections trace on each browser and presenter.
export async function navigation(browser,port,scale,renderer) {
  const page = await browser.newPage({viewport:{width:640,height:820},deviceScaleFactor:scale});
  page.setDefaultTimeout(4500);
  const errors = [];
  page.on('pageerror',error => errors.push(error.message));
  try {
    await page.goto('http://127.0.0.1:' + port + '/');
    await page.evaluate(async renderer => {
      const {mount} = await import('./host.mjs');
      window.app = await mount(document.querySelector('canvas'),'collections.wasm',{renderer});
    },renderer);
    const role = (kind,name) => page.getByRole(kind,{name,exact:true});
    const activate = locator => locator.evaluate(node => node.click());
    const expect = selector => page.waitForSelector(selector,{state:'attached'});
    const settle = () => page.waitForFunction(() => app.frames > 1 && app.idle && !app.closed);
    await settle();
    assert.equal(await page.evaluate(() => app.renderer),renderer);
    await activate(role('radio','Night'));
    await expect('[role=radio][aria-label=Night][aria-checked=true]');
    const select = role('combobox','Color');
    await activate(select);
    await expect('[role=combobox][aria-expanded=true]');
    assert.equal(await page.getByRole('option').count(),3);
    await page.keyboard.press('ArrowDown');
    await page.waitForFunction(() => {
      const id = document.querySelector('[role=combobox]').getAttribute('aria-activedescendant');
      return document.getElementById(id)?.textContent === 'Green';
    });
    await page.keyboard.press('Enter');
    await expect('[role=combobox][aria-expanded=false]');
    assert.equal(await select.textContent(),'Green');
    assert.equal(await page.getByRole('listbox').count(),0);
    await activate(select);
    await activate(role('option','Blue'));
    await expect('[role=combobox][aria-expanded=false]');
    assert.equal(await select.textContent(),'Blue');
    await activate(select);
    await activate(role('option','Green'));
    await expect('[role=combobox][aria-expanded=false]');
    await role('spinbutton','Amount').focus();
    await expect('textarea[aria-label=Amount]');
    await page.keyboard.press('ArrowUp');
    await expect('[role=spinbutton][aria-valuenow="3"]');
    await activate(role('radiogroup','stars').getByRole('radio',{name:'4'}));
    await expect('[role=radio][aria-label="4"][aria-checked=true]');
    await role('radio','4').focus();
    await page.keyboard.press('ArrowRight');
    await expect('[role=radio][aria-label="5"][aria-checked=true]');
    await page.keyboard.press('Space');
    await expect('[aria-label=stars]:not(:has([aria-checked=true]))');
    await activate(role('treeitem','Projects'));
    await expect('[role=treeitem][aria-expanded=true]');
    const leaf = role('treeitem','Notes');
    assert.equal(await leaf.getAttribute('aria-level'),'2');
    await activate(leaf);
    await expect('[role=treeitem][aria-selected=true]');
    await activate(role('button','Details'));
    await expect('[role=button][aria-expanded=true]');
    await page.getByText('Expanded content').waitFor({state:'attached'});
    await activate(role('link','Manual'));
    await page.getByText('Visits 1').waitFor({state:'attached'});
    await activate(role('button','Recent'));
    await page.getByText('Visits 2').waitFor({state:'attached'});
    assert.equal(await role('button','Recent').getAttribute('aria-pressed'),'true');
    assert.equal(await role('progressbar','Loading').getAttribute('aria-valuenow'),'0.5');
    assert.equal(await role('progressbar','Complete').getAttribute('aria-valuenow'),'0.75');
    assert.equal(await role('meter','Space').getAttribute('aria-valuetext'),'2 / 5 GB');

    await activate(role('tab','Records'));
    await expect('[role=tab][aria-label=Records][aria-selected=true]');
    const people = role('grid','people');
    assert.equal(await people.getAttribute('aria-rowcount'),'3');
    assert.equal(await people.getByRole('gridcell').count(),4);
    await activate(role('columnheader','Name'));
    await expect('[role=columnheader][aria-sort=ascending]');
    await activate(role('columnheader','Name'));
    await expect('[role=columnheader][aria-sort=descending]');
    await activate(people.getByRole('row').filter({hasText:'Tom'}));
    await expect('[role=row][aria-rowindex="3"][aria-selected=true]');
    const grid = role('grid','work');
    assert.equal(await grid.getAttribute('aria-rowcount'),'1001');
    assert(await grid.getByRole('row').count() < 30);
    await grid.focus();
    await expect('textarea[aria-label=work]');
    await page.keyboard.press('End');
    await grid.getByText('Row 999',{exact:true}).waitFor({state:'attached'});
    await page.keyboard.press('Space');
    await expect('[role=row][aria-rowindex="1001"][aria-selected=true]');
    assert.equal(await grid.evaluate(node =>
      document.getElementById(node.getAttribute('aria-activedescendant'))?.getAttribute('aria-rowindex')),'1001');
    await page.keyboard.press('Home');
    await grid.getByText('Row 0',{exact:true}).waitFor({state:'attached'});
    assert.equal(await grid.getByText('Row 999',{exact:true}).count(),0);
    await activate(role('tab','Tools'));
    await expect('[role=link][aria-current=page]');
    await activate(role('link','Inbox'));
    await page.getByText('Visits 3').waitFor({state:'attached'});
    await activate(role('link','Home'));
    await page.getByText('Visits 4').waitFor({state:'attached'});
    await activate(role('radio','Pro'));
    await expect('[role=radio][aria-label=Pro][aria-checked=true]');
    await activate(role('button','Italic'));
    await expect('[role=button][aria-label=Italic][aria-pressed=true]');
    await role('slider','Range').focus();
    await expect('textarea[aria-label=Range]');
    await page.keyboard.press('ArrowRight');
    await page.waitForFunction(() => Number(document.querySelector('[role=slider]').getAttribute('aria-valuenow')) > 0.25);
    await page.keyboard.press('Space');
    await expect('[role=slider][aria-valuetext^=Upper]');
    await page.keyboard.press('ArrowLeft');
    await page.waitForFunction(() => Number(document.querySelector('[role=slider]').getAttribute('aria-valuenow')) < 0.75);
    await activate(role('button','Save'));
    await page.getByText('Visits 5').waitFor({state:'attached'});
    assert.equal(await page.getByRole('alert').textContent(),'Read this');
    await activate(role('tab','Choices'));
    await expect('[role=treeitem][aria-selected=true]');
    assert.equal(await page.getByRole('grid').count(),0);
    await activate(role('treeitem','Projects'));
    await expect('[role=treeitem][aria-expanded=false]');
    assert.equal(await leaf.count(),0);
    await page.evaluate(() => app.close());
    assert.equal(await page.getByRole('tab').count(),0);
    await keyboardTrace(page,renderer);
    assert.deepEqual(errors,[]);
  } catch (error) {
    console.error(await page.locator('body').ariaSnapshot(),errors);
    throw error;
  } finally { await page.close(); }
}

// Replay Trace from collections.fpas on a fresh model, including intermediate Tab stops.
async function keyboardTrace(page,renderer) {
  await page.evaluate(async renderer => {
    const {mount} = await import('./host.mjs');
    window.app = await mount(document.querySelector('canvas'),'collections.wasm',{renderer});
  },renderer);
  const keys = async (...codes) => {
    for (const code of codes) {
      await page.keyboard.press(code);
      // Trace draws once without input before the next key. Let CUI commit the
      // new tab's focus order before the following Tab traverses that layout.
      await page.evaluate(() => new Promise(resolve =>
        requestAnimationFrame(() => requestAnimationFrame(resolve))));
    }
  };
  const focus = async (role,name) => {
    await page.getByRole(role,{name,exact:true}).focus();
    await page.waitForFunction(label => document.querySelector('textarea').getAttribute('aria-label') === label,name);
  };
  const expect = selector => page.waitForSelector(selector,{state:'attached'});
  await focus('combobox','Color');
  await keys('Enter','ArrowDown','Enter');
  await expect('[role=combobox][aria-expanded=false]');
  assert.equal(await page.getByRole('combobox').textContent(),'Green');
  await focus('spinbutton','Amount');
  await keys('ArrowUp');
  await expect('[role=spinbutton][aria-valuenow="3"]');
  await focus('treeitem','Projects');
  await keys('Enter');
  await expect('[role=treeitem][aria-level="2"]');
  for (let i=0;i<4;i++) await keys('Tab','Enter');
  await expect('[role=treeitem][aria-selected=true]');
  await expect('[role=button][aria-expanded=true]');
  await page.getByText('Visits 2').waitFor({state:'attached'});
  await keys('Tab','ArrowRight');
  await expect('[role=tab][aria-label=Records][aria-selected=true]');
  await keys('Tab','Tab','Enter','Enter');
  await expect('[role=columnheader][aria-sort=descending]');
  await keys('Tab','Tab','Enter');
  await expect('[role=row][aria-rowindex="3"][aria-selected=true]');
  await keys('Tab','End','Space');
  await expect('[role=row][aria-rowindex="1001"][aria-selected=true]');
  await keys('Home','Tab','Tab','ArrowRight','ArrowRight');
  await expect('[role=tab][aria-label=Tools][aria-selected=true]');
  await keys('Tab','Enter','Tab','Enter','Tab','ArrowRight');
  await expect('[role=radio][aria-label=Pro][aria-checked=true]');
  await keys('Tab','Tab','Enter');
  await expect('[role=button][aria-label=Italic][aria-pressed=true]');
  await keys('Tab','ArrowRight','Space','ArrowLeft');
  await expect('[role=slider][aria-valuetext^=Upper]');
  const slider = page.getByRole('slider');
  assert(Number(await slider.getAttribute('aria-valuemin')) > 0.25);
  assert(Number(await slider.getAttribute('aria-valuenow')) < 0.75);
  await keys('Tab','Enter');
  await page.getByText('Visits 5').waitFor({state:'attached'});
  await page.evaluate(() => app.close());
}
