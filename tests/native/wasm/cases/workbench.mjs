// [Documentation](../../../../docs/pascal/program-structure/compiler/web-widgets.md)

import assert from 'node:assert/strict';

// Check property editors, commands, timeline and curve editing in a mounted test session.
export async function workbench({page,role,activate,expect,key,focus,tab,button,status,state}) {
  const number = async (label,code,value) => {
    await role('slider',label).focus();
    await key(code);
    await state(label,'valuenow',value);
  };
  await activate(role('switch','Visible'));
  await state('Visible','checked',false);
  await status('Properties changed');
  await number('Size','ArrowRight',4);
  await number('Level','ArrowUp',0.6);
  await number('Position Y','ArrowRight',5);
  await activate(role('combobox','Shape'));
  await activate(role('option','Circle'));
  await state('Shape','expanded',false);
  await status('Circle');
  await number('Tint green','End',255);
  assert.equal(await button('Tint').getAttribute('aria-description'),'#3CFFB4');
  await activate(button('Tint'));
  await state('Tint','expanded',true);
  await activate(role('textbox','Tint hex'));
  await focus('Tint hex');
  await key('Escape');
  await state('Tint','expanded',false);
  await activate(button('Transform'));
  await state('Transform','expanded',false);
  assert.equal(await role('slider','Size').count(),0);
  await activate(button('Transform'));
  await state('Size','valuenow',4);
  await state('Level','valuenow',0.6);
  assert.equal(await page.locator('body').textContent().then(x=>x.includes('draft-property')),false);

  await tab('Commands');
  await activate(button('File'));
  await state('File','expanded',true);
  assert.equal(await role('menuitem','Debug').getAttribute('aria-disabled'),'true');
  await activate(role('menuitem','Save'));
  await status('Action save');
  await activate(button('Pin'));
  await status('Action pin');
  await tab('Readme');
  await status('Document 1 close -1');
  await activate(button('Close Main'));
  await status('Document 1 close 0');
  await activate(button('Branch'));
  await status('Action branch');
  await state('Compiling','valuenow',0.5);
  await status('Build succeeded');
  await activate(button('Debug'));
  await state('Debug','pressed',false);
  assert.equal(await page.getByText('Build succeeded',{exact:true}).count(),0);
  await activate(button('Clear log'));
  await status('Clear requested');

  await tab('Panels');
  await activate(button('Preview'));
  await status('Right panel');
  await activate(button('Close Preview'));
  await status('Panel 1');
  await status('Left panel');

  await tab('Keys');
  await activate(button('Key 2'));
  await status('Curve 1 keys 2');
  await key('ArrowUp');
  await state('Y','valuenow',0.41);
  await activate(button('Add key'));
  await status('Curve 1 keys 3');
  await state('X','valuenow',0.45);
  await activate(button('Remove key'));
  await status('Curve 1 keys 2');
  await activate(button('Add stop'));
  await status('Stop 1 points 3');
  await state('Location','valuenow',50);
  await number('Stop color blue','Home',0);
  await activate(button('Remove stop'));
  await status('Stop 1 points 2');
  await state('Remove stop','disabled',true);

  await tab('Tracks');
  await activate(button('Pan key 2'));
  await status('Track 0 key 1');
  await state('Pan key 2','pressed',true);
  await number('Playhead','End',4);
  await activate(button('Add key to Pan'));
  await status('Track 0 key 2');
  await key('Delete');
  await status('Track 0 key -1');
  await activate(button('Lock Audio'));
  await state('Track one','disabled',true);
  await activate(button('Lock Audio'));
  await expect('[aria-label="Track one"]:not([aria-disabled])');
  await activate(button('Track one'));
  await status('Track 1 key -1');
  await key('Space');
  await status('Playback');
  await activate(button('Emit'));
  await status('Span 1');
}
