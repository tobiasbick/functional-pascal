// [Documentation](../../../../docs/pascal/program-structure/compiler/web-widgets.md)

import assert from 'node:assert/strict';
import {inspectControls} from './assistive.mjs';

// Check audio, creative, composer and player controls in a mounted test session.
export async function specialized({page,role,activate,expect,key,focus,tab,button}) {
  const value = (name,number) => expect('[role=slider][aria-label="'+name+'"][aria-valuenow="'+number+'"]');
  async function adjust(name,code,number) {
    await role('slider',name).focus();
    await focus(name);
    await key(code);
    await value(name,number);
  }
  const selected = index => page.getByText('Selected '+index+' Sent 0',{exact:true}).waitFor({state:'attached'});
  await adjust('Gain','ArrowRight',3);
  await inspectControls(page,[
    {role:'slider',name:'Gain',active:true,value:3,focusDescription:'3 dB'},
    {role:'slider',name:'Fixed',disabled:true}
  ]);
  assert.equal(await page.locator('textarea').getAttribute('aria-description'),'3 dB');
  await adjust('Pan','End',5);
  assert.equal(await role('slider','Gain').getAttribute('aria-valuetext'),'3 dB');
  assert.equal(await role('slider','Pan').getAttribute('aria-orientation'),'horizontal');
  assert.equal(await role('slider','Fixed').getAttribute('aria-disabled'),'true');
  assert.equal(await role('meter','output 2').getAttribute('aria-valuenow'),'0');
  await adjust('clip','End',1);
  await activate(button('Play'));
  await button('Pause').waitFor({state:'attached'});
  await activate(button('Pause'));
  await button('Play').waitFor({state:'attached'});
  // Both actions arrive before the next frame. The second must not take
  // the first button's Enter event or overwrite its focus request.
  await page.evaluate(() => {
    document.querySelector('button[aria-label="Playback speed"]').click();
    document.querySelector('button[aria-label="Mute"]').click();
  });
  await expect('button[aria-label="Playback speed"][aria-description="1.5×"]');
  await button('Unmute').waitFor({state:'attached'});

  await tab('Studio');
  await adjust('Stops','ArrowRight',4);
  await role('slider','Dry').focus();
  await focus('Dry');
  await key('ArrowRight');
  await expect('[aria-label=Dry][aria-valuetext^="51%"]');
  await adjust('Hue','Home',0);
  await activate(role('radio','16:9'));
  await expect('[role=radio][aria-label="16:9"][aria-checked=true]');
  await activate(role('radio','Large'));
  await expect('[role=radio][aria-label=Large][aria-checked=true]');
  await activate(button('Lock color 1 #ff0000'));
  await expect('[aria-label="Lock color 1 #ff0000"][aria-pressed=true]');
  await activate(button('Shuffle'));
  await page.waitForFunction(() => !document.querySelector('[aria-label="Lock color 2 #0000ff"]'));
  assert.equal(await button('Lock color 1 #ff0000').count(),1);
  await activate(button('Lock seed'));
  await expect('[aria-label="Lock seed"][aria-pressed=true]');
  await activate(button('Remove Done'));
  await page.getByText('Removed',{exact:true}).waitFor({state:'attached'});

  await tab('Conversation');
  await activate(button('Run'));
  await selected(1);
  await activate(button('Inspect'));
  await expect('[aria-label=Inspect][aria-expanded=true]');
  assert.equal(await page.getByText('Sample input').count(),0);
  await activate(button('Notes'));
  await page.getByText('Expanded notes',{exact:true}).waitFor({state:'attached'});
  await activate(button('Guide'));
  await selected(0);
  await activate(button('Citation 3'));
  await selected(3);
  await activate(button('Check'));
  await selected(1);
  await activate(button('Good response'));
  await expect('[aria-label="Good response"][aria-pressed=true]');
  await activate(button('Bad response'));
  await expect('[aria-label="Bad response"][aria-pressed=true]');
  assert.equal(await button('Good response').getAttribute('aria-pressed'),'false');
  assert.equal(await role('meter','capacity').getAttribute('aria-valuetext'),'42 of 100 tokens');
  assert.equal(await button('Send').isDisabled(),true);
  await role('textbox','Ask').focus();
  await focus('Ask');
  await page.keyboard.insertText('Private draft');
  await expect('[aria-label=Send]:not([aria-disabled])');
  assert(!await page.locator('body').evaluate(node => node.innerHTML.includes('Private draft')));
  await activate(button('Send'));
  await page.getByText('Selected 1 Sent 1',{exact:true}).waitFor({state:'attached'});
  await expect('[aria-label=Send][aria-disabled=true]');

  await tab('Player');
  await activate(role('switch','Light'));
  await expect('[aria-label=Light][aria-checked=true]');
  await activate(button('Play'));
  await button('Pause').waitFor({state:'attached'});
  await activate(button('Pause'));
  await button('Play').waitFor({state:'attached'});
  await role('slider','Seek Recording').focus();
  await key('ArrowRight');
  await value('Seek Recording',26);
  await key('Home');
  await value('Seek Recording',0);
  await activate(role('tab','Books'));
  await expect('[aria-label=Books][aria-selected=true]');
  await tab('Sound');
  await value('Gain',3);
  await value('Pan',5);
}
