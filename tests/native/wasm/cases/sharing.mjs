// [Documentation](../../../../docs/pascal/program-structure/compiler/web-widgets.md)

import assert from 'node:assert/strict';

// Check messages, slides and image operations in a mounted test session.
export async function sharing({page,role,activate,key,focus,tab,button,status,state}) {
  const group = name => role('group',name);
  const slider = name => role('slider',name);
  assert.equal(await role('article','Sam, 08:30').textContent(),'Hello');
  await status('Lou is typing');
  await status('Total 42');
  await status('Jo, idle');
  await status('Item 10 +2');
  await state('Like','pressed','false');
  await activate(button('Like'));
  await status('Likes 1');
  await state('Like','pressed','true');
  await activate(button('Reply'));
  await status('Replying');

  await tab('Cards and slides');
  await status('Beach');
  await status('Top card');
  assert.equal(await page.getByText('Next card').count(),0);
  assert.equal(await page.getByText('Desert').count(),0);
  await activate(group('Gallery'));
  await focus('Gallery');
  await key('ArrowRight');
  await status('Slide 1');
  await status('Lake');
  await activate(button('Next slide'));
  await status('Desert');
  await state('Next slide','disabled','true');
  await activate(button('Slide 1'));
  await status('Beach');
  await activate(group('Cards'));
  await focus('Cards');
  await key('ArrowLeft');
  await status('Swipe -1');

  await tab('Images');
  await activate(button('Zoom out'));
  await status('Zoom');
  await activate(button('Fit image'));
  await status('Fit');
  await activate(group('Frame'));
  await focus('Frame');
  await key('ArrowRight');
  await status('Moved');
  await slider('Crop width').press('ArrowRight');
  await status('Resized');
  await state('Crop height','valuenow','5');
  await slider('Crop left').press('End');
  await state('Crop left','valuenow','3');
  await activate(slider('Split'));
  await focus('Split');
  await key('ArrowRight');
  await status('More');
  await state('Split','valuetext','55% Old, 45% New');

  await tab('Paint');
  await slider('Start X').press('Home');
  await state('Start X','valuetext','0%');
  await activate(button('Select area'));
  await status('Released');
  await activate(button('Scroll up'));
  await status('Scrolled');
}
