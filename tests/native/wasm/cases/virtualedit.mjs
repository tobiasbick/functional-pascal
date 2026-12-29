// [Documentation](../../../../docs/pascal/program-structure/compiler/web-widgets.md)

import assert from 'node:assert/strict';

// Check draft isolation and Tab traversal across virtual grid rows in a mounted test session.
export async function virtualedit({page,role,activate,key,focus,button,status}) {
  const grid = role('grid','Records');
  const edit = i => button('Edit Value, row '+i);
  const model = value => status('Commits '+value);
  const field = i => focus('Value, row '+i);
  assert.equal(await grid.getAttribute('aria-rowcount'),'1001');
  assert(await grid.getByRole('row').count() < 30);
  await grid.focus();
  await focus('Records');
  await key('Home');
  await key('Enter');
  await field(1);
  await page.keyboard.insertText('First');
  await key('Enter');
  await model('1 0 [First]');
  await activate(button('Edit Flag, row 1'));
  await focus('Flag, row 1');
  await page.keyboard.insertText('Done');
  await key('Enter');
  await model('2 1000 [Done]');
  assert.equal(await edit(1).textContent(),'Entry 0');
  await activate(edit(1));
  await field(1);
  await page.keyboard.insertText('Unsubmitted');
  await page.evaluate(() => { window.stale = document.querySelector('[aria-label="Edit Value, row 2"]'); });
  await page.mouse.move(240,185);
  await page.mouse.wheel(0,1800);
  await page.waitForFunction(() => !window.stale.isConnected);
  assert.equal(await grid.locator('[role=textbox]').count(),0);
  await page.evaluate(() => stale.click());
  await model('2 1000 [Done]');
  assert.equal(await page.evaluate(() => document.body.innerHTML.includes('Unsubmitted')),false);
  await grid.focus();
  await focus('Records');
  await key('End');
  await edit(1000).waitFor({state:'attached'});
  await key('F2');
  await field(1000);
  await page.keyboard.insertText('Last');
  await key('Shift+Tab');
  await field(999);
  await model('3 999 [Last]');
  await key('Escape');
  await focus('Records');
  await key('Home');
  await edit(1).waitFor({state:'attached'});
  assert.equal(await edit(1).textContent(),'Entry 0');
  await activate(edit(1));
  await field(1);
  // Keep moving across the original virtual viewport. Its old first row
  // must actually leave the DOM; focus alone must not stay on an offscreen input.
  for (let i=2;i<=16;i++) {
    await key('Tab');
    await field(i);
  }
  await page.waitForFunction(() => !document.querySelector('[aria-label="Edit Value, row 1"]'));
  assert(await grid.getByRole('row').count() < 30);
  await page.keyboard.insertText('Sixteen');
  await key('Enter');
  await model('4 15 [Sixteen]');
}
