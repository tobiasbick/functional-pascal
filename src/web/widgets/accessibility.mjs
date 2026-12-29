// [Documentation](../../../docs/pascal/program-structure/compiler/web-widgets.md)

let serial = 0;
const states = ['checked','pressed','readonly','multiline','expanded','selected','level','sort',
  'rowcount','rowindex','colcount','colindex','multiselectable','haspopup','current','valuetext','description',
  'orientation','busy','keyshortcuts','posinset','setsize'];

function attribute(node,name,value) {
  if (value === undefined) {
    if (node.hasAttribute(name)) node.removeAttribute(name);
  } else if (node.getAttribute(name) !== String(value)) node.setAttribute(name,value);
}

// Mirror the active CUI layer in reading order. Keep the same DOM nodes across frames
// so that assistive technology can retain its cursor. Keyboard input stays with CUI.
export function accessibility(edit, signal, request, pressEnter, enqueue) {
  const root = document.createElement('div');
  const fallback = edit.getAttribute('aria-label');
  root.id = 'fpas-controls-' + ++serial;
  root.style.cssText = 'position:fixed;top:0;left:0;width:1px;height:1px;clip-path:inset(50%);overflow:hidden';
  // Keep the live region in the tree. Inserting a new alert together with
  // its caption can cause a screen reader to skip or repeat the caption.
  const region = document.createElement('div');
  region.setAttribute('role','alert');
  region.setAttribute('aria-live','assertive');
  region.setAttribute('aria-atomic','true');
  root.append(region);
  let caption = '', announcement;
  function announce(text) {
    if (text === caption) return;
    caption = text;
    if (announcement !== undefined) cancelAnimationFrame(announcement);
    announcement = undefined;
    // Clear the previous layer immediately. Let focus return from a native
    // dialog before announcing the result of the operation.
    region.textContent = '';
    if (text) announcement = requestAnimationFrame(() => {
      announcement = undefined;
      region.textContent = text;
    });
  }

  const nodes = new Map(), parents = [];
  let layer, pending, activation, navigate, protectedInput, restoring;
  edit.addEventListener('keydown',event => {
    if (event.isComposing || event.ctrlKey || event.metaKey || event.altKey || !navigate) return;
    if (!navigate(event.key,event.shiftKey)) return;
    event.preventDefault();
    event.stopImmediatePropagation();
  },{signal,capture:true});
  function reset() {
    layer = {children:[]};
    parents.length = 0;
    parents.push(layer);
  }
  reset();

  function live(key,node) {
    return node && !signal.aborted && nodes.get(key) === node && node.getAttribute('aria-disabled') !== 'true';
  }
  function focus(key,activate,choose=false) {
    const node = nodes.get(key);
    if (!live(key,node)) return;
    if (node.type === 'password' && node !== document.activeElement) {
      // The resulting focus event queues the CUI focus request.
      node.focus({preventScroll:true});
      return;
    }
    if (node.type !== 'password') {
      edit.hidden = false;
      edit.focus({preventScroll:true});
    }
    enqueue(() => {
      if (live(key,node)) {
        pending = {key,activate};
        if (choose) node.choose();
      }
    },{focus:true,barrier:!!activate || choose});
  }
  function create(item,key) {
    const node = document.createElement(item.secret ? 'input' : item.role === 'button' ? 'button' : 'div');
    if (item.secret) {
      // Let the browser identify a protected entry to the screen reader.
      // A labelled textarea alone still permits character echo.
      node.type = 'password';
      node.autocomplete = item.secret === 'code' ? 'one-time-code' : 'off';
      if (item.secret === 'code') node.inputMode = 'numeric';
    }
    nodes.set(key,node);
    node.id = root.id + '-' + ++serial;
    if (node.tagName === 'BUTTON') node.type = 'button';
    if (item.adjust) {
      node.tabIndex = -1;
      node.onkeydown = event => {
        if (!live(key,node)) return;
        const step = {ArrowRight:1,ArrowUp:1,ArrowLeft:-1,ArrowDown:-1,
          PageUp:10,PageDown:-10,Home:-Infinity,End:Infinity}[event.key];
        if (typeof step !== 'number') return;
        event.preventDefault();
        enqueue(() => { if (live(key,node)) node.adjust(step); });
      };
    } else if (item.choose) {
      node.tabIndex = -1;
      node.onclick = event => {
        event.stopPropagation();
        if (!live(key,node)) return;
        if (node.controlId) focus(key,false,true);
        // A browser file picker requires the original user activation.
        else if (node.immediate) node.choose();
        else enqueue(() => { if (live(key,node)) node.choose(); });
      };
      if (item.role === 'radio') {
        node.onkeydown = event => {
          const next = {ArrowRight:node.nextElementSibling,ArrowDown:node.nextElementSibling,
            ArrowLeft:node.previousElementSibling,ArrowUp:node.previousElementSibling,
            Enter:node,' ':node}[event.key];
          if (!next) return;
          event.preventDefault();
          next.focus({preventScroll:true});
          next.click();
        };
      } else if (node.tagName !== 'BUTTON') node.onkeydown = event => {
        if (event.key !== 'Enter' && event.key !== ' ') return;
        event.preventDefault();
        node.click();
      };
    } else if (item.id) {
      node.tabIndex = -1;
      node.onfocus = () => { if (!restoring) focus(key,false); };
      node.onclick = event => {
        event.stopPropagation();
        focus(key,node.action);
      };
    }
    return node;
  }
  signal.addEventListener('abort',() => {
    if (protectedInput) protectedInput.value = '';
    announce('');
    root.remove();
    nodes.clear();
    pending = activation = undefined;
    reset();
  },{once:true});

  return {
    mount() {
      edit.after(root);
      edit.setAttribute('aria-controls',root.id);
      return {root,current:() => protectedInput || edit};
    },
    begin(title,target) {
      // A tour can leave one earlier control interactive under its spotlight.
      function find(items) {
        for (const item of items) {
          if (item.hidden) continue;
          if (item.id === target) return item;
          const child = item.children && find(item.children);
          if (child) return child;
        }
      }
      const anchor = target && find(layer.children);
      layer = {title,children:anchor ? [anchor] : []};
      parents.push(layer);
    },
    end() { parents.pop(); },
    anchor(id) {
      const item = parents.at(-1).children.at(-1);
      if (item?.id === id) return item;
    },
    add(item) { parents.at(-1).children.push(item); },
    enter(item) {
      item.children = [];
      parents.at(-1).children.push(item);
      parents.push(item);
    },
    leave() { parents.pop(); },
    before(core) {
      if (!pending) return;
      const item = nodes.get(pending.key);
      if (item) {
        const ui = core.web_context();
        // A request takes effect when the new control is submitted. Retire
        // the old target first so a key in the same frame reaches only one.
        if (core.cui_focused_id(ui) !== item.controlId) core.cui_focus_id(ui,0);
        core.cui_focus_id(ui,item.controlId);
        if (pending.activate) activation = pending.key;
      }
      pending = undefined;
    },
    update(focused) {
      navigate = undefined;
      const live = new Set(), alerts = [];
      const previous = document.activeElement;
      const restore = previous === edit || (previous?.type === 'password' && root.contains(previous));
      let active, description, secret, label = layer.title || fallback;
      function render(parent,items,path) {
        let next = parent.firstChild, descendant;
        for (const [i,item] of items.entries()) {
          if (item.hidden) continue;
          if (item.role === 'alert') {
            alerts.push(item.text);
            continue;
          }
          const key = path + '/' + (item.id || item.key || '@' + i) + ':' + (item.secret || item.role || 'text');
          live.add(key);
          const node = nodes.get(key) || create(item,key);
          item.node = node;
          node.choose = item.choose;
          node.adjust = item.adjust;
          node.immediate = item.immediate;
          node.action = item.action;
          node.controlId = item.focusId || item.id;
          if (node !== next) parent.insertBefore(node,next);
          next = node.nextSibling;
          attribute(node,'role',item.secret ? undefined : item.role);
          attribute(node,'aria-label',item.role && item.role !== 'heading' ? item.label : undefined);
          attribute(node,'aria-disabled',item.disabled || undefined);
          for (const name of states) attribute(node,'aria-' + name,item[name]);
          attribute(node,'aria-valuemin',item.min);
          attribute(node,'aria-valuemax',item.max);
          attribute(node,'aria-valuenow',item.value);
          if (node.tagName === 'BUTTON' || item.secret) node.disabled = !!item.disabled;
          if (item.secret) node.readOnly = !!item.readonly;
          if (item.children) {
            const child = render(node,item.children,key);
            if (item.owner) {
              attribute(item.owner.node,'aria-controls',node.id);
              attribute(item.owner.node,'aria-activedescendant',child);
              if (item.owner.id === focused && child) active = child;
            } else if (item.role === 'row' && child) descendant = child;
            else attribute(node,'aria-activedescendant',child);
            if (item.focused) active = child;
          } else {
            if (item.expanded === false || (item.role === 'combobox' && !item.expanded)) {
              node.removeAttribute('aria-controls');
              node.removeAttribute('aria-activedescendant');
            }
            const text = item.text ?? (!item.role || item.role === 'heading' ? item.label : '') ?? '';
            if (node.textContent !== text) node.textContent = text;
          }
          if (item.active) descendant = node.id;
          if (item.id && item.id === focused) {
            if (item.secret && !item.disabled) {
              secret = node;
              continue;
            }
            navigate = !item.disabled && item.navigate;
            label = item.label || node.textContent || fallback;
            // Some accessibility trees expose only the numeric slider value.
            // Keep the units and the committed grid cell on the focused input.
            description = item.valuetext ?? item.focusDescription;
            active = node.getAttribute('aria-activedescendant') || node.id;
            if (key === activation && !item.disabled && item.action) {
              // Activate only after a frame confirms the same scoped control still owns focus.
              pressEnter();
            }
          }
        }
        return descendant;
      }
      attribute(root,'role',layer.title === undefined ? 'group' : 'dialog');
      attribute(root,'aria-modal',layer.title === undefined ? undefined : true);
      attribute(root,'aria-label',label);
      render(root,layer.children,'');
      announce(alerts.join('\n'));
      for (const [key,node] of nodes) {
        if (!live.has(key)) {
          node.remove();
          nodes.delete(key);
        }
      }
      attribute(edit,'aria-label',label);
      attribute(edit,'aria-description',description);
      attribute(edit,'aria-activedescendant',active);
      if (protectedInput !== secret) {
        if (protectedInput) {
          protectedInput.value = '';
          protectedInput.tabIndex = -1;
        }
        protectedInput = secret;
        if (secret) secret.tabIndex = 0;
        else edit.hidden = false;
        if (restore) {
          restoring = true;
          try { (secret || edit).focus({preventScroll:true}); }
          finally { restoring = false; }
        }
        edit.hidden = !!secret;
      }
      activation = undefined;
      reset();
    }
  };
}
