// [Documentation](../../../docs/pascal/program-structure/compiler/web-widgets.md)

import {gestures} from './gestures.mjs';

function menus(watch,tree,{core}) {
  watch('menu_begin user_menu_begin context_menu_begin',w => {
    const context = w.kind === 'context_menu_begin';
    const user = w.kind === 'user_menu_begin';
    const label = w.name();
    const id = w.scope ^ (context ? 0xc7c : user ? 0x05e4 ^ 0x3e40 : 0x3e40);
    const p = core.cui__popup_get(w.ui,id,0);
    const expanded = !!p && !!w.view.getUint8(p+32);
    if (context) {
      if (w.choose(id,0,{label,expanded,haspopup:'menu'})) core.cui__popup_set(w.ui,id,+!expanded);
    } else {
      w.show(w.controls[0],{label,expanded,haspopup:'menu'});
    }
    // CUI can submit an outgoing popup for its closing animation.
    if (w.result) tree.enter({role:'menu',label,key:id,hidden:!expanded});
  });
  watch('menu_end user_menu_end context_menu_end',() => tree.leave(),{layout:false});
  watch('menu_label',w => { tree.add({text:w.name()}); },{layout:false});
  watch('menu_separator',() => tree.add({role:'separator'}),{layout:false});
  watch('split_button_ex',w => {
    const [main,more] = w.controls;
    const label = w.name();
    const rows = w.popups.filter(c => c.id && c.label);
    w.show(main,{label});
    const owner = w.show(more,{label:'More '+label,expanded:!!rows.length,haspopup:'menu'});
    if (rows.length) {
      tree.enter({role:'menu',owner,label});
      for (const row of rows) w.command(row,{role:'menuitem'});
      tree.leave();
    }
  });
}

// Keep confirmation and hold timing inside CUI. A single assistive click
// can focus a hold button, but cannot bypass its continuous press.
export function actions(watch,tree,abi) {
  const {core,state,part,label} = abi;
  menus(watch,tree,abi);
  watch('copy_button',w => {
    w.show(w.controls[0],{label:w.name()});
  });
  watch('confirm_button_ex',w => {
    const armed = !!core.web_confirm_armed(w.ui,w.scope);
    w.show(w.controls[0],{label:w.name(),pressed:armed,
      description:armed ? 'Activate again to confirm or press Escape to cancel.' : 'Requires confirmation.'});
  });
  watch('hold_button_ex',w => {
    const opts = w.values[1];
    const duration = opts && w.view.getFloat32(opts+4,true) || 1.2;
    w.show(w.controls[0],{label:w.name(),action:false,keyshortcuts:'Space Enter',
      description:'Hold Space or Enter for '+Number(duration.toPrecision(6))+' seconds.'});
  });
  watch('reactions',w => {
    const [key,items,count] = w.values;
    const name = w.name();
    tree.enter({role:'group',label:name,key:w.scope});
    for (let i=0;i<count;i++) {
      const row = w.controls[i], item = items+12*i;
      if (row) w.show(row,{label:label('reaction',key,row.id,name+' '+(i+1)),
        pressed:!!w.view.getUint8(item+8),description:String(w.read(item+4))});
    }
    tree.leave();
  });
  watch('speed_dial_ex',w => {
    const [key,items,count,opts] = w.values;
    const name = w.name(key,opts && w.title(opts+12));
    const s = state(w.ui,w.scope,1);
    const expanded = !!s && !!w.view.getUint8(s);
    w.show(w.controls[0],{label:name,expanded});
    if (expanded) {
      tree.enter({role:'group',label:name,key:w.scope ^ 0xf10a7});
      for (let i=0;i<count;i++) {
        const id = part(w.scope ^ 0xa0,i);
        w.show(w.popups.find(c => c.id === id),{label:w.title(items+i*8+4)});
      }
      tree.leave();
    }
  });
  return gestures(watch,tree,abi);
}
