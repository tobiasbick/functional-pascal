// [Documentation](../../../../docs/pascal/program-structure/compiler/web-widgets.md)

import assert from 'node:assert/strict';

// Check chart values, hit indices and instrument controls in a mounted test session.
export async function plots({page,role,activate,key,focus,tab}) {
  const group = name => role('group',name);
  const hit = index => page.getByText('Hit '+index,{exact:true}).waitFor({state:'attached'});
  const button = (chart,name) => group(chart).getByRole('button',{name,exact:true});
  const sample = value => page.getByText(value,{exact:true}).waitFor({state:'attached'});
  await sample('Ready');
  assert.match(await role('status','Rate').textContent(),/12 Hz Stable/);
  await group('dots').focus();
  await focus('dots');
  await key('End');
  await key('Enter');
  await sample('Sample 2 time 10 total 10');
  await activate(button('dots','Point 2, One 3, Two 2'));
  await sample('Sample 1 time 5 total 5');
  await group('markers').focus();
  await focus('markers');
  await key('Home');
  await key('ArrowRight');
  await button('markers','Event 1, 3').waitFor({state:'attached'});
  await activate(button('markers','Event 3, 6'));
  await sample('Event index 2');
  await key('ArrowLeft');
  await button('markers','Event 3, 5').waitFor({state:'attached'});

  await tab('Heat');
  await activate(button('matrix','Blue, B, 4'));
  await hit(3);
  await activate(button('dates','2024-02-29, 2 visits'));
  await hit(1);
  assert.equal(await group('dates').getByRole('button').count(),65);
  await activate(button('dates','Next data'));
  await activate(button('dates','2024-05-07, 2 visits'));
  await hit(69);
  await activate(button('dates','Previous data'));
  await button('dates','2024-02-28, 2 visits').waitFor({state:'attached'});
  assert.equal(await button('areas','East, 6').getAttribute('aria-pressed'),'true');
  await activate(button('areas','West, 4'));
  await hit(1);
  await activate(button('radar','Time, Count 2'));
  await hit(2);
  await activate(button('path','Finish'));
  await hit(1);
  await activate(button('path','Start to Finish, 2'));
  await hit(2);

  await tab('Regions');
  for (const [index,id] of ['stages','cells','share','scores'].entries()) {
    await activate(button(id,index%2 ? 'West, 4' : 'East, 6'));
    await hit(index%2);
  }
  await activate(button('rings','Steps, 0.5'));
  await hit(0);
  assert.equal(await group('read-only').getByRole('button').count(),0);
  assert.match(await group('read-only').textContent(),/West, 4/);

  await tab('Series');
  assert.match(await role('status','Temperature').textContent(),/18/);
  await activate(button('cloud','Green, x 6, y 7'));
  await hit(2);
  assert.equal(await role('meter','Speed').getAttribute('aria-valuetext'),'20 km/h');
  await activate(group('prices').getByRole('button',{name:/^June, open 3, high 5/}));
  await hit(1);
  await tab('Basic');
  assert.match(await group('trend').textContent(),/June, Count 5/);
  assert.match(await group('bars').textContent(),/July, Count 2/);
  assert.match(await group('parts').textContent(),/South, 4/);
  assert.match(await group('space').textContent(),/Used, 6/);
  assert.equal(await role('meter','Progress').getAttribute('aria-valuenow'),'0.75');
}
