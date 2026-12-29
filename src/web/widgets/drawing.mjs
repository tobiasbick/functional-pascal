// [Documentation](../../../docs/pascal/program-structure/compiler/web-widgets.md)

import {boards} from './boards.mjs';
import {formatting} from './formatting.mjs';

// Compose names for controls whose pictures, labels and handlers live on
// different CUI nodes. Each action goes back to the original CUI control.
export function drawing(watch,tree,abi) {
  const {caption} = abi;
  formatting(watch,tree);
  watch('toolbar_radio_ex',w => {
    const [,items,count,index,opts] = w.values;
    const labels = opts && w.read(opts+4) || items;
    tree.enter({role:'radiogroup',key:w.scope,label:w.name()});
    for (let i=0;i<Math.min(count,w.controls.length);i++)
      w.show(w.controls[i],{label:w.title(labels+i*4),role:'radio',checked:w.read(index) === i});
    tree.leave();
  });
  watch('toolbar_cycle_ex',w => {
    const [,items,count,index,opts] = w.values;
    const current = w.read(index);
    w.show(w.controls[0],{label:opts && w.title(opts+8) || w.name(),
      description:current < count ? w.title(items+current*4) : undefined});
  });
  watch('result_card_ex',w => {
    const [key,,title,opts] = w.values;
    w.show(w.controls[0],{label:w.name(key,caption(title)),description:opts ?
      [w.title(opts+4),w.title(opts+8)].filter(Boolean).join(', ') : undefined});
  });
  watch('selection_bar_ex',w => {
    const [,,actions,count,opts] = w.values;
    if (!opts || !w.read(opts+4)) return;
    const flags = w.read(opts+4);
    let selected = 0;
    for (let i=0;i<w.read(opts+8);i++) if (w.view.getUint8(flags+i)) selected++;
    if (!selected) return;
    const items = w.popups.filter(c => c.id && c.popup === w.scope);
    if (!items.length) return;
    tree.enter({role:'toolbar',key:w.scope,label:selected+' selected'});
    w.command(items[0],{label:'Clear selection'});
    for (let i=0;i<count;i++) w.command(items[i+1],{label:w.title(actions+i*12+4)});
    tree.leave();
  });
  watch('canvas_controls_ex',w => {
    const [,view,opts] = w.values;
    const toggles = opts && w.read(opts+28);
    const count = opts && w.read(opts+32);
    const zoom = Math.round(100*w.view.getFloat32(view+8,true))+'%';
    for (const [i,label] of ['Zoom in','Zoom level','Zoom out','Fit content'].entries())
      w.show(w.controls[i],{label,description:i === 1 ? zoom : undefined});
    for (let i=0;i<count;i++) {
      const t = toggles+i*12;
      const on = w.read(t+8);
      w.show(w.controls[i+4],{label:w.title(t+4),pressed:on ? !!w.view.getUint8(on) : undefined});
    }
    for (const option of w.popups) if (option.id && option.label)
      w.command(option,{label:option.label});
  });
  return boards(watch,tree,abi);
}
