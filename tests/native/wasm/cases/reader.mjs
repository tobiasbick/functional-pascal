// [Documentation](../../../../docs/pascal/program-structure/compiler/web-widgets.md)

import assert from 'node:assert/strict';

// Check reader navigation, help cards and status messages in a mounted test session.
export async function reader({page,role,activate,key,focus,tab,button,status,state}) {
  const pages = role('navigation','Pages');
  await state('Page 1','current','page');
  await state('Previous page','disabled','true');
  assert.equal(await role('list','Steps').locator('[aria-current=step]').textContent(),'Read');
  await activate(button('Next page'));
  await status('Page 2');
  await activate(button('Page 24'));
  await status('Page 24');
  await state('Next page','disabled','true');
  await activate(button('Previous page'));
  await status('Page 23');
  await page.setViewportSize({width:298,height:900});
  await page.waitForFunction(() => document.querySelectorAll('[aria-label=Pages] [role=button]').length <= 5);
  assert.equal(await pages.getAttribute('aria-description'),'23 of 24');
  await activate(button('Page 1'));
  await status('Page 1');
  await page.setViewportSize({width:720,height:900});
  await activate(role('link','Summary'));
  await status('Section 1');
  await state('Summary','current','location');
  await activate(role('link','Overview'));
  await status('Section 0');
  await state('Overview','current','location');
  await activate(button('Info'));
  await status('Information');
  await focus('Info');
  await key('F1');
  await state('Help','expanded','true');
  await status('Article help');
  await key('Escape');
  await state('Help','expanded','false');
  await activate(button('Help'));
  await status('Article help');
  await key('Escape');
  await state('Info','expanded','false');
  await tab('Feedback');
  await state('Upload','busy','true');
  await state('Alex','description','online');
  await status('Created, Monday, Ready for review');
  assert.equal(await role('group','Participants').getByRole('img').count(),2);
  await status('1 more');
  await status('No matches');
  await activate(button('Reload'));
  await status('Refreshed');
}
