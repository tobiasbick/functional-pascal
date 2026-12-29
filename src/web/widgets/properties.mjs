// [Documentation](../../../docs/pascal/program-structure/compiler/web-widgets.md)

// A CUI scrubber edits a number with arrows and becomes a text field on Enter.
export function numberField(w,c,label,value,min,max,suffix='') {
  if (!c) return;
  if (c.role === 'textbox') { w.show(c,{label}); return; }
  const exact = Number(value.toPrecision(7));
  const bounds = min<max ? {min,max} : {};
  w.show(c,{role:min<max ? 'slider' : 'spinbutton',label,value:exact,action:false,
    valuetext:suffix ? exact+' '+suffix : undefined,...bounds});
}

// Use the native hexadecimal editor in an open popup. The four direct
// channel adjustments share the same RGBA bytes as the visual picker.
export function color(w,c,label,p) {
  if (!c) return false;
  const hex = w.popups.find(x => x.role === 'textbox');
  w.show(c,{label,description:c.label,expanded:!!hex,haspopup:'dialog'});
  if (hex) {
    w.show(hex,{label:label+' hex'});
    return false;
  }
  let changed = false;
  for (const [i,name] of ['red','green','blue','alpha'].entries()) {
    const next = w.range(c.id,i,{label:label+' '+name,value:w.view.getUint8(p+i),
      min:0,max:255,disabled:c.disabled},1);
    if (next != null) {
      w.view.setUint8(p+i,next);
      changed = true;
    }
  }
  return changed;
}
