// [Documentation](../../../../docs/pascal/program-structure/compiler/web-widgets.md)

import assert from 'node:assert/strict';

// Check editable request fields and nested query conditions in a mounted test session.
export async function devtools({page,role,activate,key,focus,tab,button,status,state}) {
  const headers = role('group','headers');
  const locked = role('group','locked');
  const command = name => headers.getByRole('button',{name,exact:true});
  const control = (kind,name) => role('group','filter').getByRole(kind,{name,exact:true});
  const secrets = async () => {
    const tree = await page.locator('textarea + div').evaluate(el => el.outerHTML);
    assert.doesNotMatch(tree,/masked-draft|fixed-value|local\/path/);
  };
  await secrets();
  assert.equal(await locked.getByRole('checkbox').getAttribute('aria-disabled'),'true');
  assert.equal(await locked.getByRole('textbox').first().getAttribute('aria-readonly'),'true');
  assert.equal(await command('Secret, row 1').getAttribute('aria-pressed'),'true');
  await activate(headers.getByRole('checkbox').first());
  await state('Enabled, row 1','checked',false);
  await status('Pairs 1');
  await activate(command('Toggle visibility, row 1'));
  await key('End');
  await secrets();
  await activate(command('Secret, row 1'));
  await state('Secret, row 1','pressed',false);
  await activate(headers.getByRole('textbox',{name:'Key, row 2'}));
  await focus('Key, row 2');
  await page.keyboard.insertText('New');
  await status('Pairs 2');
  await activate(command('Remove, row 2'));
  await status('Pairs 1');

  await tab('Rules');
  await activate(control('button','Match any, group 1'));
  await state('Match any, group 1','pressed',true);
  await activate(control('combobox','Field, condition 1'));
  await state('Field, condition 1','expanded',true);
  await activate(role('option','Color'));
  await state('Field, condition 1','expanded',false);
  await control('combobox','Value, condition 1').waitFor({state:'attached'});
  await activate(control('combobox','Value, condition 1'));
  await role('option','Blue').waitFor({state:'attached'});
  await key('ArrowDown');
  await key('Enter');
  assert.equal(await control('combobox','Value, condition 1').textContent(),'Blue');
  await activate(control('button','Add group'));
  await status('Rules 4');
  await activate(control('button','Remove group 2'));
  await status('Rules 2');
  await activate(control('button','Add condition'));
  await status('Rules 3');
  await activate(control('button','Remove condition 2'));
  await status('Rules 2');

  await tab('Patterns');
  await activate(button('Ignore case'));
  await state('Ignore case','pressed',true);
  await status('Matches 2');
  await activate(role('radio','Custom'));
  await state('Custom','checked',true);
  await activate(role('textbox','Cron expression'));
  await focus('Cron expression');
  await key('Control+a');
  await page.keyboard.insertText('x');
  await status('Invalid schedule');
  await activate(role('radio','Hourly'));
  await status('Valid schedule');

  await tab('Requests');
  await secrets();
  await activate(role('combobox','HTTP method'));
  await activate(role('option','POST'));
  await status('Method 1');
  await activate(button('Send'));
  await status('Submitted');
  await activate(button('POST /save'));
  await status('Endpoint 1 try -1');
  await state('POST /save','expanded',true);
  await activate(button('Try it'));
  await status('Endpoint 1 try 1');

  await tab('Features');
  const local = role('switch','Compact, Local');
  assert.equal(await local.getAttribute('aria-checked'),'false');
  assert.equal(await role('switch','Compact, Test').getAttribute('aria-checked'),'true');
  assert.equal(await button('Share Compact, Test, 25%').count(),1);
  await activate(local);
  await status('Environment 0');
  await state('Compact, Local','checked',true);
  await activate(button('Share Compact, Local, 100%'));
  await activate(button('50%'));
  await button('Share Compact, Local, 50%').waitFor({state:'attached'});
}
