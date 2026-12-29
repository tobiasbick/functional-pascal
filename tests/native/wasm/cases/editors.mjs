// [Documentation](../../../../docs/pascal/program-structure/compiler/web-widgets.md)

import assert from 'node:assert/strict';
import {inspectControls} from './assistive.mjs';

// Check grid edits, row selection and tree expansion in a mounted test session.
export async function editors({page,role,activate,expect,settle,key,type,focus}) {
  await settle();
  const model = value => page.getByText('Commits ' + value,{exact:true}).waitFor({state:'attached'});
  const people = role('treegrid','people');
  const documents = role('treegrid','documents');
  const editing = name => expect('[role=gridcell] [role=textbox][aria-label="' + name + '"]');
  await inspectControls(page,[
    {role:'treegrid',name:'people'},
    {role:'gridcell',name:'Edit City, row 1, Bonn'},
    {role:'button',name:'Edit Name, row 1',description:'Ada'}
  ]);
  await people.focus();
  await focus('people');
  await key('Home');
  await inspectControls(page,[{role:'gridcell',name:'Edit Name, row 1, Ada',
    focusDescription:'Edit Name, row 1, Ada'}]);
  assert.equal(await page.locator('textarea').getAttribute('aria-description'),'Edit Name, row 1, Ada');
  await key('Enter');
  await editing('Name, row 1');
  await focus('Name, row 1');
  assert.equal(await page.locator('textarea').getAttribute('aria-description'),null);
  await type('Draft');
  await inspectControls(page,[{role:'textbox',name:'Name, row 1',active:true}],'Draft');
  assert.equal(await page.locator('body').textContent().then(s => s.includes('Draft')),false);
  await key('Escape');
  await focus('people');
  await model('0 Ada Bonn Tom Kiel');
  await key('Enter');
  await editing('Name, row 1');
  await type('Zoë');
  await key('Enter');
  await model('1 Zoë Bonn Tom Kiel');
  await key('ArrowDown');
  await key('Enter');
  await editing('Name, row 2');
  await type('Max');
  await people.focus();
  await model('2 Zoë Bonn Max Kiel');
  await documents.focus();
  await focus('documents');
  await key('Home');
  await key('ArrowRight');
  await key('ArrowDown');
  await key('Enter');
  await page.getByText('Activated 1',{exact:true}).waitFor({state:'attached'});
  assert.equal(await documents.locator('[role=row][aria-selected=true][aria-level="2"]').count(),1);
  await activate(role('button','Toggle Workspace'));
  await expect('[aria-label=documents][aria-rowcount="2"]');
  assert.equal(await role('button','plan.txt').count(),0);
  await activate(role('button','Workspace'));
  await page.getByText('Activated 0',{exact:true}).waitFor({state:'attached'});
  await activate(role('button','Toggle Workspace'));
  await activate(role('button','plan.txt'));
  await page.getByText('Activated 1',{exact:true}).waitFor({state:'attached'});
  await activate(documents.getByRole('columnheader',{name:'Size'}));
  await expect('[aria-label=documents] [role=columnheader][aria-sort=ascending]');
  await activate(role('button','Staff'));
  await expect('[aria-label=people] [role=row][aria-level="1"][aria-expanded=true]');
  await activate(role('button','Edit City, row 2'));
  await editing('City, row 2');
  await type('Münche');
  await type('n');
  // Seven UTF-8 bytes fit before the terminator. Switching backwards in row
  // order commits this cell and opens the requested one on the next frame.
  await activate(role('button','Edit Name, row 1'));
  await editing('Name, row 1');
  await model('3 Zoë Bonn Max Münche');
  await type('Mia');
  await activate(role('button','Edit City, row 1'));
  await editing('City, row 1');
  await model('4 Mia Bonn Max Münche');
  await type('Paris');
  await key('Escape');
  await model('4 Mia Bonn Max Münche');
  const header = people.getByRole('columnheader',{name:'Name'});
  for (const order of ['ascending','descending']) {
    await activate(header);
    await expect('[aria-label=people] [role=columnheader][aria-sort='+order+']');
  }
  await role('button','Edit Name, row 1').filter({hasText:'Max'}).waitFor({state:'attached'});
  await activate(role('button','Edit Name, row 1'));
  await editing('Name, row 1');
  await type('Kai');
  await key('Enter');
  await model('5 Mia Bonn Kai Münche');
  await page.evaluate(() => {
    for (const name of ['Ready','Away'])
      document.querySelector('[role=checkbox][aria-label='+name+']').click();
  });
  await expect('[role=checkbox][aria-label=Ready][aria-checked=true]');
  await expect('[role=checkbox][aria-label=Away][aria-checked=true]');
  await role('searchbox','Search records').focus();
  await focus('Search records');
  await type('abc');
  await page.getByText('Filter 3 3',{exact:true}).waitFor({state:'attached'});
  await activate(role('button','Edit City, row 1'));
  await editing('City, row 1');
  await type('Lost');
  await page.evaluate(() => { window.stale = document.querySelector('[aria-label="Edit City, row 2"]'); });
  await page.setViewportSize({width:370,height:820});
  await page.waitForFunction(() => !document.querySelector('[aria-label=people] [aria-colindex="3"]'));
  assert.equal(await people.getByRole('columnheader').count(),2);
  assert.equal(await people.getByRole('gridcell').count(),4);
  assert.equal(await people.getAttribute('aria-colcount'),'3');
  await page.evaluate(() => stale.click());
  await page.setViewportSize({width:640,height:820});
  await role('button','Edit City, row 1').waitFor({state:'attached'});
  assert.equal(await role('button','Edit City, row 1').textContent(),'Münche');
  assert.equal(await people.locator('[role=textbox]').count(),0);
  await model('5 Mia Bonn Kai Münche');
  // A horizontal cursor addresses other editors and disclosures without
  // changing CUI's vertical row navigation or tree-table arrow semantics.
  const column = value => page.waitForFunction(value => {
    const id = document.querySelector('textarea').getAttribute('aria-activedescendant');
    return document.getElementById(id)?.getAttribute('aria-colindex') === value;
  },String(value));
  await people.focus();
  await focus('people');
  await key('End');
  await key('ArrowLeft');
  await key('ArrowLeft');
  await column(1);
  await key('Enter');
  await expect('[aria-label=Staff][aria-expanded=false]');
  await key('ArrowRight');
  await column(2);
  await key('ArrowRight');
  await column(3);
  await key('F2');
  await editing('City, row 2');
  await page.keyboard.insertText('Köln');
  await key('Shift+Tab');
  await editing('Name, row 2');
  await model('6 Mia Köln Kai Münche');
  await page.keyboard.insertText('Nia');
  await key('Tab');
  await editing('City, row 2');
  await model('7 Nia Köln Kai Münche');
  await key('Escape');
  await focus('people');
  await key('ArrowUp');
  await column(3);
  await key('Enter');
  await editing('City, row 1');
  await key('Escape');
  await model('7 Nia Köln Kai Münche');
  // The second displayed name maps to the first model slot after sorting.
  // Use real CSS coordinates at either device scale.
  await page.mouse.dblclick(213,148);
  await editing('Name, row 2');
  await type('Ida');
  await key('Enter');
  await model('8 Ida Köln Kai Münche');

  // A grid changes its CUI editor without moving focus out of the textarea.
  await activate(role('button','Edit Name, row 2'));
  await editing('Name, row 2');
  await page.evaluate(() => {
    window.testClipboard.readText = () => new Promise(resolve => { window.reply = resolve; });
  });
  await key('Control+v');
  await page.waitForFunction(() => !!window.reply);
  await key('Tab');
  await editing('City, row 2');
  await page.evaluate(() => window.reply('Late'));
  await key('Enter');
  await model('9 Ida Köln Kai Münche');
  await activate(role('button','Edit City, row 2'));
  await editing('City, row 2');
  await page.evaluate(() => { window.testClipboard.readText = async () => 'Łódź'; });
  await key('Control+v');
  await key('Enter');
  await model('10 Ida Łódź Kai Münche');
  await activate(role('button','Edit Name, row 2'));
  await editing('Name, row 2');
  await page.evaluate(() => {
    const field = document.querySelector('textarea');
    for (const name of ['compositionstart','compositionupdate','compositionend'])
      field.dispatchEvent(new CompositionEvent(name,{data:'明'}));
  });
  await key('Tab');
  await editing('City, row 2');
  await model('11 明 Łódź Kai Münche');
  await key('Escape');
  await settle();

  // An idle application must pick up a new system preference without input.
  const reduced = await page.evaluate(() => matchMedia('(prefers-reduced-motion: reduce)').matches);
  const frames = await page.evaluate(() => app.frames);
  await page.emulateMedia({reducedMotion:reduced ? 'no-preference' : 'reduce'});
  await page.waitForFunction(([before,old]) => app.frames > before &&
    matchMedia('(prefers-reduced-motion: reduce)').matches !== old,[frames,reduced]);
  await settle();
  await model('11 明 Łódź Kai Münche');
}
