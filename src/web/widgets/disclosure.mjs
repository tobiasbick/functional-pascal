// [Documentation](../../../docs/pascal/program-structure/compiler/web-widgets.md)

import {documents} from './documents.mjs';

function checklist(w,tree,{part}) {
  const [key,items,count,opts] = w.values;
  const label = w.name(key,opts && w.title(opts+4));
  tree.enter({role:'list',key:w.scope,label,description:opts ? w.title(opts+8) || undefined : undefined});
  let index = 0;
  for (let i=0;i<count;i++) {
    const p = items+16*i;
    const toggle = part(w.scope,i) ^ 0xc1;
    const row = w.controls[index];
    if (!row || row.id !== toggle) continue;
    tree.enter({role:'listitem',key:toggle});
    w.show(row,{role:'checkbox',label:w.title(p),checked:!!w.view.getUint8(p+12),
      description:w.title(p+4) || undefined});
    index++;
    const action = w.title(p+8);
    if (action && w.controls[index]?.label === action) w.show(w.controls[index++],{label:action});
    tree.leave();
  }
  tree.leave();
}

function popovers(watch,tree,{core}) {
  watch('popover_begin hover_card_begin confirm_popover_ex',w => {
    const hover = w.kind === 'hover_card_begin';
    const confirm = w.kind === 'confirm_popover_ex';
    const id = hover ? w.scope ^ 0x4c4d : w.scope;
    const p = core.cui__popup_get(w.ui,id,0);
    const open = !!p && !!w.view.getUint8(p+32);
    const owner = w.anchor;
    if (owner) {
      owner.haspopup = 'dialog';
      owner.expanded = open;
    }
    const label = w.name();
    if (hover) {
      if (owner) owner.keyshortcuts = 'F1';
      tree.add({role:'button',key:'hint'+id,label,expanded:open,haspopup:'dialog',
        focusId:owner?.id,disabled:w.disabled || owner?.disabled,choose:w.toggleCard});
    }
    if (confirm) {
      if (!open) return;
      const title = w.popups.find(c => c.text)?.text || label;
      tree.enter({role:'dialog',owner,key:id,label:title});
      for (const c of w.popups) {
        // The confirmation popup initially forces focus to its default
        // button. Address the chosen button directly, without sending Enter.
        if (c.id) w.command(c,{id:c.id});
        else if (c.text !== title) tree.add({text:c.text});
      }
      tree.leave();
    } else if (w.result) {
      tree.enter({role:'dialog',owner,key:id,label,hidden:!open});
    }
  });
  watch('popover_end hover_card_end',() => tree.leave(),{layout:false});
}

// The painter can still build a concealed child while animating. Use the
// requested open state for exposure, including disabled nested actions.
export function disclosure(watch,tree,abi) {
  documents(watch,tree,abi);
  popovers(watch,tree,abi);
  watch('checklist_ex',w => checklist(w,tree,abi));
  watch('banner_ex',w => {
    const [key,shown] = w.values;
    if (shown && !w.view.getUint8(shown)) return;
    tree.add({role:'status',text:abi.caption(key)});
    for (const c of w.controls) w.show(c,{label:c.label || 'Dismiss banner'});
  });
  watch('expandable_card_begin veil_begin_ex',w => {
    const [key,value,opts] = w.values;
    const veil = w.kind === 'veil_begin_ex';
    const expanded = !!w.view.getUint8(value);
    const label = w.name(key,veil && opts ? w.title(opts+4) : undefined);
    const description = opts && w.title(opts+(veil ? 8 : 4));
    const owner = w.show(w.controls[0],{label,expanded,description:description || undefined});
    if (veil || w.result) tree.enter({role:'group',label,owner,key:w.scope,hidden:!expanded});
  });
  watch('expandable_card_end veil_end',() => tree.leave(),{layout:false});
  watch('expandable_text_ex',w => {
    const toggle = w.controls[0];
    const p = abi.state(w.ui,w.scope,9);
    const expanded = !toggle || !!p && !!w.view.getUint8(p+8);
    if (toggle) w.show(toggle,{label:w.name(),expanded});
    if (expanded) tree.add({text:abi.caption(w.values[1])});
  });
  watch('countdown_ex',w => {
    const seconds = Math.max(0,Math.ceil(w.values[1]));
    tree.add({role:'timer',key:w.scope,label:w.name(),text:seconds+' seconds remaining'});
  },{layout:false});
}
