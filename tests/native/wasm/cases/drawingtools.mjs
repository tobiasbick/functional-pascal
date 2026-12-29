// [Documentation](../../../../docs/pascal/program-structure/compiler/web-widgets.md)

import assert from 'node:assert/strict';

// Check diagram editing, board commands and formatting in a mounted test session.
export async function drawingtools({page,role,activate,key,focus,tab,button,status,state}) {
  const press = name => activate(button(name));
  await press('Move');
  await status('Button 0 1');
  await state('Move','pressed','true');
  await activate(role('radio','Clone'));
  await status('Button 1 1');
  await state('Clone','checked','true');
  await press('Brush');
  await status('Button 2 1');
  await state('Brush','description','Square');
  await press('Add image');
  await status('Button 4 0');
  await press('Bold');
  await status('Bold');
  await state('Bold','pressed','true');
  await press('Text style');
  await state('Text style','expanded','true');
  await activate(role('menuitemradio','Title'));
  await state('Text style','description','Title');
  await status('Size 56');
  await press('Alignment');
  await activate(role('menuitemradio','Align right'));
  await state('Alignment','description','Align right');
  await press('List');
  await activate(role('menuitemradio','Checklist'));
  await state('List','description','Checklist');
  await press('blue');
  await status('Blue');
  await tab('Files');
  await activate(role('checkbox','Lake.png'));
  await state('Lake.png','checked','true');
  await press('Copy');
  await status('Bulk 1');
  await press('Clear selection');
  await state('Lake.png','checked','false');
  await press('Preview');
  await status('Opened');

  await tab('Graph view');
  await status('Output Output pin');
  await activate(role('group','Input'));
  await focus('Input');
  await key('ArrowRight');
  await status('Positioned');
  await press('Show grid');
  await status('Options');
  await state('Show grid','pressed','false');
  await press('Zoom in');
  await status('Moved');
  await press('Fit content');

  await tab('Board view');
  await activate(role('checkbox','Review'));
  await state('Review','checked','true');
  await status('Edited To do');
  await press('Edit title of card 1');
  await focus('title of card 1');
  await key('Control+a');
  await page.keyboard.insertText('Ship');
  await key('Enter');
  await status('Edited Ship');
  await press('Edit link 1 to 2');
  await focus('link 1 to 2');
  await key('Control+a');
  await page.keyboard.insertText('After');
  await key('Enter');
  await status('Named After');
  await press('Add card');
  await status('Create');
  await press('Connect from card 2');
  await press('Connect to card 1');
  await status('Connect 2 1');
  await button('Remove link 2 to 1').waitFor({state:'attached'});
  await press('Remove link 1 to 2');
  await status('Remove link');
  assert.equal(await button('Remove link 1 to 2').count(),0);
  await press('Delete card 2');
  await role('group','Card 2').waitFor({state:'detached'});
  await button('Remove link 2 to 1').waitFor({state:'detached'});
  assert.equal(await role('group','Card 1').count(),1);
}
