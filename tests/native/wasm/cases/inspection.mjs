// [Documentation](../../../../docs/pascal/program-structure/compiler/web-widgets.md)

import assert from 'node:assert/strict';

// Check diagnostics, event traces and code coverage in a mounted test session.
export async function inspection({role,activate,key,focus,tab,button,status,state}) {
  await activate(button('Run all'));
  await status('Run all tests');
  await activate(button('Run Beta'));
  await status('Run 1 open -1');
  await activate(button('Open Alpha'));
  await status('Run -1 open 0');
  await activate(button('Passed 1'));
  await state('Passed 1','pressed',false);
  assert.equal(await button('Run Beta').count(),0);
  await activate(button('Read io.pas:13:2'));
  await status('Frame 0');

  await tab('Source');
  await activate(button('abc Add file'));
  await status('Revision 0');
  await activate(button('main.pas 80.0% 50.0% 100.0%'));
  await status('File 0');

  await tab('Health');
  await activate(button('2024-02-29, 50%'));
  await status('Service 0 day 1');
  await activate(button('Bucket 2, Calls 3'));
  await status('Range changed');
  await state('Bucket 2, Calls 3','pressed',true);
  await role('slider','First bucket').focus();
  await key('Home');
  await state('Bucket 1, Calls 1','pressed',true);
  await role('slider','Last bucket').focus();
  await key('End');
  await state('Bucket 3, Calls 2','pressed',true);
  await activate(button('A Archive'));
  await status('Key 15');
  await activate(button('Ctrl'));
  await state('Ctrl','pressed',true);
  assert.equal(await button('A Archive').count(),0);

  await tab('Timing');
  await activate(button('Write'));
  await status('Span 1');
  await state('Write','pressed',true);
  await activate(button('Queue'));
  await state('Queue','expanded',false);
  assert.equal(await button('Write').count(),0);
  await activate(role('option','contents'));
  await status('Selected 1');
  await state('contents','selected',true);
  await key('Enter');
  await status('Open 1');

  await tab('Changes');
  await role('group','graph').focus();
  await focus('graph');
  await key('ArrowRight');
  await key('Enter');
  await status('Open 0');
  await activate(button('Second'));
  await state('Second','pressed',true);
  await activate(role('option','Finish'));
  await status('Selected 0');
  await key('Enter');
  await status('Open 0');

  await tab('Checks');
  await activate(button('Verify'));
  await status('Selected 1');
  await state('Verify','pressed',true);
  await activate(button('Open Expected name'));
  await status('Problem 0');
}
