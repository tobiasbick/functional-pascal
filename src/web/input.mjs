// [Documentation](../../docs/pascal/program-structure/compiler/web.md)

const keys = ['','Tab','Enter','Escape','Backspace','Delete','Space','ArrowLeft','ArrowRight',
  'ArrowUp','ArrowDown','Home','End','PageUp','PageDown',
  ...Array.from('ABCDEFGHIJKLMNOPQRSTUVWXYZ', x => 'Key' + x),
  ...Array.from('0123456789', x => 'Digit' + x),
  'Minus','Equal','Comma','Period','Slash',
  ...Array.from({length:12}, (_, i) => 'F' + (i + 1)),
  'BracketLeft','BracketRight','Semicolon','Quote','Backslash','Backquote'];

// Route browser events to the session queue. Return a callback that invalidates
// pending input on a focus request or a change of the active CUI field.
export function listen(canvas, edit, inputs, signal, send, redraw, clipboard, touchScroll) {
  const on = (target, key, fn) => target.addEventListener(key, fn, {signal});
  const privateField = node => node?.type === 'password' && inputs.root.contains(node);
  const input = (name,fn) => {
    on(edit,name,fn);
    on(inputs.root,name,e => { if (privateField(e.target)) fn(e); });
  };
  let epoch = 0, composing = false, owner;
  const point = e => {
    const rect = canvas.getBoundingClientRect();
    send(1, Math.round((e.clientX - rect.left) * 64), Math.round((e.clientY - rect.top) * 64));
  };
  const touch = e => touchScroll && e.pointerType === 'touch';
  let finger;
  // Keep the initial point as the scroll target. Commit the button only after
  // a tap, a hold or a horizontal drag so that a swipe never activates a row.
  function press() {
    clearTimeout(finger.timer);
    finger.drag = true;
    inputs.current().focus({preventScroll:true});
    point(finger);
    send(2, 0, 1);
  }
  function endTouch(e, cancel) {
    if (!finger || finger.id !== e.pointerId) return;
    clearTimeout(finger.timer);
    if (!cancel && !finger.pan && !finger.drag) press();
    if (finger.drag) {
      if (cancel) send(1, -64, -64);
      else point(e);
      send(2, 0, 0);
    }
    finger = undefined;
  }
  on(window, 'blur', () => {
    if (finger) endTouch({pointerId:finger.id}, true);
  });
  signal.addEventListener('abort', () => clearTimeout(finger?.timer), {once:true});
  on(canvas, 'pointermove', e => {
    if (!touch(e)) return point(e);
    if (!finger || finger.id !== e.pointerId) return;
    if (!finger.pan && !finger.drag) {
      const dx = Math.abs(e.clientX - finger.clientX), dy = Math.abs(e.clientY - finger.clientY);
      if (Math.max(dx,dy) < 8) return;
      if (dx > dy) press();
      else {
        clearTimeout(finger.timer);
        finger.pan = true;
        point(finger);
      }
    }
    if (finger.drag) return point(e);
    send(4, 0, Math.round((e.clientY - finger.lastY) * 1.6));
    finger.lastY = e.clientY;
  });
  on(canvas, 'lostpointercapture', e => {
    if (touch(e)) return endTouch(e, true);
    if (e.buttons) for (const button of buttons) send(2, button, 0);
  });
  on(canvas, 'pointerleave', e => {
    if (!touch(e) || e.isPrimary) send(3);
  });
  const buttons = [0,2,1];
  on(canvas, 'pointerdown', e => {
    if (e.button > 2) return;
    if (touch(e) && (!e.isPrimary || finger)) return;
    epoch++;
    e.preventDefault();
    canvas.setPointerCapture(e.pointerId);
    if (touch(e)) {
      finger = {id:e.pointerId, clientX:e.clientX, clientY:e.clientY, lastY:e.clientY,
        timer:setTimeout(press,220)};
      return;
    }
    inputs.current().focus({preventScroll:true});
    point(e);
    send(2, buttons[e.button], 1);
  });
  on(canvas, 'pointerup', e => {
    if (touch(e)) return endTouch(e, false);
    if (e.button > 2) return;
    point(e);
    send(2, buttons[e.button], 0);
  });
  on(canvas, 'pointercancel', e => {
    if (touch(e)) return endTouch(e, true);
    for (const button of buttons) send(2, button, 0);
    send(3);
  });
  on(canvas, 'contextmenu', e => e.preventDefault());
  on(canvas, 'wheel', e => {
    e.preventDefault();
    point(e);
    const scale = e.deltaMode === 1 ? 64 : e.deltaMode === 2 ? 640 : 1.6;
    send(4, Math.round(-e.deltaX * scale), Math.round(-e.deltaY * scale));
  });
  function invalidate() {
    epoch++;
    composing = false;
    inputs.current().value = '';
  }
  const focus = active => {
    invalidate();
    send(7, Number(active));
  };
  const outside = node => node !== edit && !privateField(node);
  input('focusin', e => { if (outside(e.relatedTarget)) focus(true); });
  input('focusout', e => {
    e.target.value = '';
    if (outside(e.relatedTarget)) focus(false);
  });
  on(window, 'blur', () => focus(false));
  on(window, 'focus', () => focus(!outside(document.activeElement)));
  input('compositionstart', () => { composing = true; });
  input('compositionupdate', e => send(9, 0, 0, 0, e.data));
  input('compositionend', e => {
    if (composing && e.data) send(6, 0, 0, 0, e.data);
    composing = false;
    e.target.value = '';
  });
  input('input', e => {
    if (composing || e.isComposing) return;
    if (e.inputType !== 'insertCompositionText' && e.inputType !== 'insertFromComposition' && e.data)
      send(6, 0, 0, 0, e.data);
    e.target.value = '';
  });
  const paste = async () => {
    const ticket = ++epoch;
    try {
      const value = await clipboard.readText();
      if (!signal.aborted && epoch === ticket) send(8, 0, 0, 0, value);
    } catch {
      if (!signal.aborted && epoch === ticket) send(9);
    }
  };
  const key = e => {
    const down = e.type === 'keydown';
    const altGraph = e.getModifierState?.('AltGraph');
    const control = (e.ctrlKey && !altGraph) || e.metaKey;
    const mods = +e.shiftKey | (control ? 2 : 0) | (e.altKey && !altGraph ? 4 : 0);
    // CUI_KEY_NONE releases a shortcut modifier even when the next input
    // is an IME commit, a paste or a pointer action without a keydown.
    if (/^(Shift|Control|Alt|Meta)(Left|Right)$/.test(e.code)) {
      send(5,0,Number(down),mods);
      return;
    }
    if (e.isComposing || composing) return;
    const code = keys.indexOf(e.code);
    if (code < 1) return;
    if (e.code === 'KeyV' && control) {
      e.preventDefault();
      if (down && !e.repeat) void paste();
      return;
    }
    if (down && ['Tab','Escape','Enter'].includes(e.code)) epoch++;
    // CUI moves the caret and the active control. Moving the empty IME
    // textarea as well makes a screen reader announce a blank line.
    if (e.code === 'Tab' || e.code === 'Enter' || control || (code >= 7 && code <= 14)) e.preventDefault();
    send(5, code, Number(down), mods);
  };
  input('keydown', key);
  input('keyup', key);
  input('paste', e => {
    e.preventDefault();
    if (e.clipboardData) send(8, 0, 0, 0, e.clipboardData.getData('text/plain'));
  });
  const resize = new ResizeObserver(redraw);
  resize.observe(canvas);
  signal.addEventListener('abort', () => resize.disconnect(), {once:true});
  on(window, 'resize', redraw);
  function watchScale() {
    const media = matchMedia('(resolution: ' + devicePixelRatio + 'dppx)');
    media.addEventListener('change', () => { redraw(); watchScale(); }, {signal, once:true});
  }
  watchScale();
  // Several cell editors share the same textarea. A DOM focus event alone
  // cannot distinguish an old clipboard or composition reply from a new one.
  return id => {
    if (id === undefined || id !== owner) invalidate();
    owner = id;
  };
}
