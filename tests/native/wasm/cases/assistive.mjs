// [Documentation](../../../../docs/pascal/program-structure/compiler/web-widgets.md)

import assert from 'node:assert/strict';

function property(node,name) {
  return node.properties?.find(field => field.name === name)?.value;
}

// On Chromium, check the browser accessibility tree behind page. Match each
// expected control by role and name. The active control must be the actual
// descendant of the focused IME input. Exclude private text from the tree.
export async function inspectControls(page,expected,privateText) {
  const context = page.context();
  if (context.browser().browserType().name() !== 'chromium') return;
  const session = await context.newCDPSession(page);
  try {
    const {nodes} = await session.send('Accessibility.getFullAXTree');
    if (privateText) assert(!JSON.stringify(nodes).includes(privateText),'Private input in the accessibility tree');
    const visible = nodes.filter(node => !node.ignored);
    const focus = visible.find(node => node.role.value === 'textbox' && property(node,'focused')?.value);
    for (const {role,name,active,focused,description,value,disabled,focusDescription} of expected) {
      const match = visible.find(node => node.role.value === role && node.name?.value === name &&
        (!active || node !== focus));
      assert(match,'Missing ' + role + ' ' + name);
      if (focused) assert.equal(match,focus);
      if (active) {
        assert.equal(focus?.name?.value,name);
        const targets = property(focus,'activedescendant')?.relatedNodes;
        assert.equal(targets?.length,1);
        assert.equal(targets[0].backendDOMNodeId,match.backendDOMNodeId);
      }
      if (description !== undefined) assert.equal(match.description?.value,description);
      if (focusDescription !== undefined) assert.equal(focus?.description?.value,focusDescription);
      if (value !== undefined) assert.equal(match.value?.value,value);
      if (disabled !== undefined) assert.equal(property(match,'disabled')?.value,disabled);
    }
  } finally { await session.detach(); }
}

// Observe the live region before and after each frame, including after
// teardown. Hidden layers and replaced alerts must not publish stale text.
export async function alertUpdates(page) {
  const values = await page.evaluate(async () => {
    const {accessibility} = await import('./widgets/accessibility.mjs');
    const edit = document.createElement('textarea');
    const controller = new AbortController();
    document.body.append(edit);
    const tree = accessibility(edit,controller.signal);
    const {root} = tree.mount();
    const region = root.querySelector('[role=alert]');
    const metadata = [region.getAttribute('aria-live'),region.getAttribute('aria-atomic'),region.textContent];
    const add = text => tree.add({role:'alert',text});
    const update = (...messages) => {
      messages.forEach(add);
      tree.update(0);
    };
    const next = () => new Promise(resolve => requestAnimationFrame(resolve));
    const events = [];
    const changes = new MutationObserver(list => {
      for (const change of list) for (const child of change.addedNodes) events.push(child.textContent);
    });
    try {
      changes.observe(region,{childList:true});
      update('Old');
      update('Current');
      await next();
      update('Current');
      await next();
      update('First','Second');
      await next();
      update('Replaced');
      add('Behind dialog');
      tree.begin('Confirm');
      tree.end();
      tree.update(0);
      const hidden = region.textContent;
      await next();
      update('Closed');
      controller.abort();
      await next();
      return {metadata,events,hidden,closed:!region.isConnected && !region.textContent};
    } finally { changes.disconnect(); controller.abort(); edit.remove(); }
  });
  assert.deepEqual(values,{
    metadata:['assertive','true',''],events:['Current','First\nSecond'],hidden:'',closed:true
  });
}
