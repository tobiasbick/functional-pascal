// [Documentation](../../../../docs/pascal/program-structure/compiler/web-widgets.md)

import assert from 'node:assert/strict';

// Check guided steps and motion controls in a mounted test session.
export async function guides({page,role,activate,key,tab,button,status,state}) {
  for (const text of ['Working','Ready','A message','Write','Read','Morning','In focus','Typed'])
    await status(text);
  assert.equal(await role('progressbar','Loading').count(),1);
  await state('Explorer','description','Running');
  await state('Photos','description','3 notifications');
  await activate(button('Photos'));
  await status('App 1');

  const start = () => activate(role('tab','Walkthrough'));
  await start();
  await state('Welcome','modal','true');
  await status('Explore the controls');
  await status('1 of 2');
  assert.equal(await page.getByRole('tab').count(),0);
  await activate(button('Continue'));
  await state('Volume','modal','true');
  await status('Turn the dial');
  await status('2 of 2');
  assert.equal(await role('slider','Gain').count(),0);
  await activate(button('Back'));
  await state('Welcome','modal','true');
  await key('ArrowRight');
  await state('Volume','modal','true');
  await activate(button('Finish'));
  await status('Completed');
  await status('Tour closed');
  assert.equal(await role('slider','Gain').count(),1);
  await tab('Effects');
  await start();
  await state('Welcome','modal','true');
  await key('Escape');
  await status('Dismissed');
}
