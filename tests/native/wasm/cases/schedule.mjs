// [Documentation](../../../../docs/pascal/program-structure/compiler/web-widgets.md)

import assert from 'node:assert/strict';

// Check day, task and card selection and rescheduling in a mounted test session.
export async function schedule({role,activate,expect,key,focus,tab,button,status,state}) {
  const grid = role('grid','month');
  const desc = (name,part) => expect('[aria-label="'+name+'"][aria-description*="'+part+'"]');
  await grid.focus();
  await focus('month');
  await key('ArrowRight');
  await state('2024-02-29','selected',true);
  await key('Enter');
  await status('Activate 29');
  await activate(role('gridcell','2024-02-27'));
  await state('2024-02-27','selected',true);
  await key('ArrowRight');
  await state('2024-02-28','selected',true);
  assert.equal(await grid.getAttribute('aria-activedescendant'),
    await role('gridcell','2024-02-28').getAttribute('id'));
  await activate(button('Release'));
  await status('Appointment 0');
  await role('slider','Move Release').focus();
  await key('ArrowRight');
  await status('Move 0 days 1');
  await activate(button('Next month'));
  await state('month','description','March 2024');
  await activate(button('Previous month'));
  await state('month','description','February 2024');

  await tab('Week');
  await activate(button('Conference'));
  await status('Open day 0');
  await key('ArrowRight');
  await status('Day 1');
  await key('ArrowDown');
  await desc('Conference','2024-02-27, 9:15–10:15');
  await key('Shift+ArrowDown');
  await desc('Conference','9:15–10:30');

  await tab('Tasks');
  await activate(button('Design'));
  await status('Open 0 0 3');
  await key('ArrowRight');
  await status('Task 0 1 4');
  await key('Shift+ArrowRight');
  await status('Task 0 1 5');
  await desc('Design','through 2024-03-01, 50%');
  await desc('Publish','Milestone');
  await activate(button('Locked'));
  await status('Open 0 1 2');
  await key('ArrowRight');
  await status('Open 0 1 2');
  await desc('Locked','Read only');

  await tab('Board');
  await activate(button('Add card to Ready'));
  await status('Add 1');
  await activate(button('Open Outline'));
  await status('Card 41');
  await key('Space');
  await state('Open Outline','pressed',true);
  await key('ArrowRight');
  await status('Ready, position 1');
  await key('Enter');
  await status('Move 41 from 0 to 1 at 0');
  await key('Space');
  await key('Escape');
  await state('Open Outline','pressed',false);
}
