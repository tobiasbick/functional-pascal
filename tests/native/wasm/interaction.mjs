// [Documentation](../../../docs/pascal/program-structure/compiler/web.md)

import assert from 'node:assert/strict';

// Activate a DOM control as an assistive client and check the resulting FPAS model.
export async function interactions(browser,port,scale,renderer) {
  const page = await browser.newPage({viewport:{width:580,height:640},deviceScaleFactor:scale});
  const errors = [];
  page.on('pageerror',error => errors.push(error.message));
  page.setDefaultTimeout(7000);
  try {
    await page.goto('http://127.0.0.1:' + port + '/');
    await page.evaluate(async renderer => {
      const {mount} = await import('./host.mjs');
      window.fileErrors = [];
      window.app = await mount(document.querySelector('canvas'),'interaction.wasm',{
        renderer,browse:true,onFileError:error => fileErrors.push(error.name)
      });
    },renderer);
    const role = (name,kind='button') => page.getByRole(kind,{name,exact:true});
    const activate = (name,kind) => role(name,kind).evaluate(node => node.click());
    const changed = label => page.getByText(label,{exact:true}).waitFor({state:'attached'});
    const settle = () => page.waitForFunction(() => app.frames > 1 && app.idle && !app.closed);
    await settle();
    assert.equal(await page.evaluate(() => app.renderer),renderer);
    assert.equal(await role('Controls','heading').count(),1);
    assert(await role('Unavailable').isDisabled());
    await activate('Unavailable');
    await activate('Add');
    await changed('Count 1');
    await activate('Notify','checkbox');
    await page.waitForSelector('[role=checkbox][aria-checked=true]',{state:'attached'});
    await activate('Active','switch');
    await page.waitForSelector('[role=switch][aria-checked=false]',{state:'attached'});
    await role('level','slider').focus();
    await page.waitForFunction(() => document.querySelector('textarea').getAttribute('aria-label') === 'level');
    await page.keyboard.press('ArrowRight');
    await page.waitForFunction(() => Number(document.querySelector('[role=slider]').getAttribute('aria-valuenow')) > 5);
    for (const [open,title,close] of [['Dialog','Confirm','Done'],['Sheet','Summary','Return']]) {
      await activate(open);
      await role(title,'dialog').waitFor({state:'attached'});
      assert.equal(await role('Add').count(),0);
      await page.setViewportSize({width:540,height:590});
      await page.waitForFunction(w => document.querySelector('canvas').width === w,540*scale);
      await activate(close);
      await role('Add').waitFor({state:'attached'});
      await page.setViewportSize({width:580,height:640});
      await settle();
    }
    await activate('Commands');
    await role('Commands','dialog').waitFor({state:'attached'});
    await changed('Second');
    assert.equal(await page.getByRole('option',{selected:true}).textContent(),'First');
    await page.keyboard.press('ArrowDown');
    await page.waitForFunction(() => {
      const id = document.querySelector('textarea').getAttribute('aria-activedescendant');
      return document.getElementById(id)?.textContent === 'Second';
    });
    await page.keyboard.press('Enter');
    await changed('Command 1');
    await activate('Commands');
    await changed('Second');
    await page.keyboard.insertText('zzz');
    await changed('No results found');
    assert.equal(await page.getByRole('option').count(),0);
    await page.keyboard.press('Escape');
    await role('Add').waitFor({state:'attached'});
    await activate('Commands');
    await changed('Second');
    await page.keyboard.insertText('frs');
    await role('Second','option').waitFor({state:'detached'});
    await activate('First','option');
    await changed('Command 0');
    await settle();
    await avatars(page,activate,changed,settle);
    assert.deepEqual(errors,[]);
  } finally { await page.close(); }
}

async function avatars(page,activate,changed,settle) {
  const sample = () => page.evaluate(() => {
    const canvas = document.querySelector('canvas');
    const scale = devicePixelRatio;
    const rgba = canvas.getContext('2d').getImageData(58*scale,95*scale,1,1).data;
    return Array.from(rgba);
  });
  const image = async color => Buffer.from(await page.evaluate(color => {
    const canvas = document.createElement('canvas');
    canvas.width = canvas.height = 8;
    const ctx = canvas.getContext('2d');
    ctx.fillStyle = color;
    ctx.fillRect(0,0,8,8);
    return canvas.toDataURL().split(',')[1];
  },color),'base64');
  async function drop(name,bytes,x = 58) {
    await page.evaluate(({name,data,x}) => {
      const dataTransfer = new DataTransfer();
      dataTransfer.items.add(new File([Uint8Array.from(data)],name,{type:'image/png'}));
      document.querySelector('canvas').dispatchEvent(new DragEvent('drop',
        {dataTransfer,clientX:x,clientY:95,cancelable:true}));
    },{name,data:[...bytes],x});
  }
  await drop('unused.png',await image('#000000'),540);
  await changed('Unclaimed unused.png');
  await drop('Grün.png',await image('#00ff00'));
  await changed('Grün.png');
  await changed('Uploaded');
  await settle();
  assert.deepEqual(await sample(),[0,255,0,255]);
  await drop('broken.png',[1,2,3]);
  await page.waitForFunction(() => fileErrors.length === 1);
  assert.deepEqual(await sample(),[0,255,0,255]);
  const chooser = page.waitForEvent('filechooser');
  await activate('User');
  const picker = await chooser;
  assert(!picker.isMultiple());
  await picker.setFiles({name:'blue.png',mimeType:'image/png',buffer:await image('#0000ff')});
  await changed('blue.png');
  await settle();
  assert.deepEqual(await sample(),[0,0,255,255]);
  await page.evaluate(() => {
    const decode = window.createImageBitmap;
    window.createImageBitmap = file => new Promise(resolve => window.finish = () => resolve(decode(file)));
  });
  await drop('late.png',await image('#ff0000'));
  await page.evaluate(async () => {
    app.close();
    finish();
    await new Promise(resolve => requestAnimationFrame(() => requestAnimationFrame(resolve)));
  });
  assert(await page.evaluate(() => app.closed && app.idle && fileErrors.length === 1 &&
    !document.querySelector('[role=group], [role=dialog], textarea, input')));
}
