// [Documentation](../../../../docs/pascal/program-structure/compiler/web-widgets.md)

import assert from 'node:assert/strict';

// Check source listings, JSON paths, disclosures and popovers in a mounted test session.
export async function details({page,role,activate,key,tab,button,status,state}) {
  const documentTree = role('tree','Request');
  const json = documentTree.getByRole('treeitem');
  assert.equal(await json.count(),3);
  await status('return 2 + 3;');
  await activate(button('Copy Sum'));
  await page.waitForFunction(() => window.copied === 'return 2 + 3;');
  const items = json.filter({hasText:'"items"'});
  assert.equal(await items.getAttribute('aria-expanded'),'false');
  await activate(items);
  await status('Selected items');
  await activate(documentTree.locator('[aria-level="3"]'));
  await status('Selected items[0]');
  const name = json.filter({hasText:'[open]'});
  await activate(name);
  await status('Selected items[0].name');
  assert.equal(await name.getAttribute('aria-level'),'4');
  assert.equal(await name.getAttribute('aria-selected'),'true');
  assert.equal(await name.getAttribute('aria-expanded'),null);
  await activate(items);
  await status('Selected items');
  assert.equal(await name.count(),0);
  const panes = role('separator','Panes');
  await panes.press('ArrowRight');
  await status('Larger');
  await panes.press('Home');
  await status('Smaller');
  assert(Number(await panes.getAttribute('aria-valuenow')) > 0.1);

  await tab('Disclosure');
  const absent = text => page.waitForFunction(value =>
    !document.querySelector('textarea + div').outerHTML.includes(value),text);
  await absent('Hidden by default');
  await activate(button('Reveal note'));
  await status('Hidden by default');
  await state('Reveal note','expanded','true');
  await activate(button('Reveal note'));
  await state('Reveal note','expanded','false');
  await absent('Hidden by default');
  await activate(button('Update'));
  await status('Update requested');
  await activate(button('Dismiss banner'));
  await status('Dismissed');
  await absent('New release');
  await activate(button('Details'));
  await status('More information');
  await activate(button('Details'));
  await state('Details','expanded','false');
  await absent('More information');
  await activate(button('Review account'));
  await status('Run 0');
  await activate(role('checkbox','Account'));
  await status('Step 0');
  await state('Account','checked','true');
  await activate(button('Complete'));
  await status('Run 1');
  assert.match(await role('timer','Reminder').textContent(),/^\d+ seconds remaining$/);
  await activate(button('Notes'));
  await status('Toggled');
  await state('Notes','expanded','true');

  await tab('Popups');
  await activate(button('Show options'));
  await state('Show options','expanded','true');
  await activate(role('dialog','Options').getByRole('button',{name:'Inspect'}));
  await status('Inspected');
  await key('Escape');
  await state('Show options','expanded','false');
  await absent('aria-label="Inspect"');
  await activate(button('Request'));
  await state('Request','expanded','true');
  await activate(button('Back'));
  await state('Request','expanded','false');
  await status('Asked');
  await activate(button('Request'));
  await activate(role('dialog','Continue?').getByRole('button',{name:'Accept'}));
  await status('Accepted');
}
