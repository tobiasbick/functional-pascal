// [Documentation](../../../../docs/pascal/program-structure/compiler/web-widgets.md)

import assert from 'node:assert/strict';

// Check date ranges, time columns and clock hands in a mounted test session.
export async function appointments({role,activate,key,tab,button,status,state}) {
  const inGroup = (region,name) => region.getByRole('button',{name,exact:true});
  const inline = role('group','Calendar');
  await activate(inGroup(inline,'2024-02-29'));
  await status('Span 2024-2-29 to 0-0-0');
  await activate(inGroup(inline,'2024-03-01'));
  await status('Span 2024-2-29 to 2024-3-1');
  await state('2024-03-01','pressed','true');

  await activate(button('Departure'));
  const day = role('dialog','Departure');
  await inGroup(day,'2024-01-29').waitFor({state:'attached'});
  assert.equal(await inGroup(day,'2024-02-28').getAttribute('aria-pressed'),'true');
  await state('Choose a month','description','February 2024');
  await activate(inGroup(day,'Choose a month'));
  await activate(inGroup(day,'Choose a year'));
  await inGroup(day,'Previous 12 years').waitFor({state:'attached'});
  await activate(inGroup(day,'2024'));
  await inGroup(day,'Previous year').waitFor({state:'attached'});
  await activate(inGroup(day,'Feb 2024'));
  await activate(inGroup(day,'2024-02-29'));
  await status('Day 2024-2-29');
  await state('Departure','expanded','false');
  assert.equal(await button('Departure').getAttribute('aria-controls'),null);
  await activate(button('Stay'));
  const stay = role('dialog','Stay');
  await inGroup(stay,'Last 7 days').waitFor({state:'attached'});
  await activate(inGroup(stay,'2024-02-26'));
  await status('Span 2024-2-26 to 0-0-0');
  await activate(inGroup(stay,'2024-02-20'));
  await status('Span 2024-2-20 to 2024-2-26');
  await state('Stay','expanded','false');
  await state('2024-02-22','pressed','true');

  await tab('Times');
  await activate(button('Local'));
  const group = name => role('radiogroup',name);
  const option = (kind,name) => group(kind).getByRole('radio',{name,exact:true});
  await state('PM','checked','true');
  assert.equal(await group('Minute').getByRole('radio').count(),4);
  await activate(option('Period','AM'));
  await status('Time 1 30');
  await activate(option('Hour','12'));
  await status('Time 0 30');
  await activate(option('Minute','45'));
  await status('Time 0 45');
  await key('Escape');
  await state('Local','expanded','false');
  await activate(button('Arrival'));
  await activate(option('Hour','22'));
  await status('Time 22 45');
  await activate(option('Minute','05'));
  await status('Time 22 5');
  await key('Escape');
  await state('Arrival','expanded','false');
  await activate(button('Set minutes'));
  await state('Set minutes','pressed','true');
  await role('slider','Minutes').press('End');
  await status('Time 22 59');
  await role('slider','Hours').press('ArrowUp');
  await status('Time 23 59');
  await state('Hours','valuenow','23');
  await role('slider','Minutes').press('Home');
  await status('Time 23 0');
}
