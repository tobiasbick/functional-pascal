// [Documentation](../../../docs/pascal/program-structure/compiler/web-widgets.md)

import {color,numberField} from './properties.mjs';

// The active document has a native keyboard target. The remaining tabs
// select by pointer on press, so return the same typed result for activation.
function documents(w,tree) {
  const [,tabs,n,selected,opts] = w.values;
  const index = w.view.getInt32(selected,true);
  const close = !w.view.getUint8(opts+5);
  const items = w.nodes.filter(x => x.id && x.label);
  tree.enter({role:'tablist',key:w.scope,label:w.name()});
  for (let i=0;i<n;i++) {
    const p = tabs+16*i, c = items[i];
    const label = w.title(p);
    const description = w.view.getUint8(p+12) ? 'Unsaved changes' : w.title(p+8) || undefined;
    if (w.choose(w.scope,i,{id:c?.id,role:'tab',label,selected:i === index,description}) && i !== index) {
      w.view.setInt32(selected,i,true);
      w.view.setUint8(w.output,1);
    }
  }
  tree.leave();
  if (close) for (let i=0;i<n;i++) {
    if (w.choose(w.scope,'close'+i,{label:'Close '+w.title(tabs+16*i)})) w.view.setInt32(w.output+4,i,true);
  }
}

// Keep the log filter, level toggles and text in the same order as CUI.
function log(w,tree,{core,caption}) {
  const id = w.scope;
  const pressed = i => !!core.web_log_state(w.ui,id,i);
  for (let i=0;i<5;i++) w.show(w.controls[i],{pressed:pressed(i)});
  const [filter,follow,copy,clear,lines] = w.controls.slice(5);
  w.show(filter);
  w.show(follow,{pressed:pressed(5)});
  w.show(copy,{label:'Copy lines'});
  w.show(clear,{label:'Clear log'});
  w.page(core.web_log_state(w.ui,id,-1),i => {
    const text = caption(core.web_log_text(w.ui,id,w.values[1],i));
    if (text) tree.add({text});
  },{id:lines?.id});
}

// Mirror the commands, document tabs and panels of a desktop scene.
export function desktop(watch,tree,abi) {
  const {core,caption} = abi;
  watch('inspector_group',w => {
    w.show(w.controls[0],{label:w.name(),expanded:!!w.result});
  });
  watch('prop_bool_ex',w => {
    w.show(w.controls[0],{label:w.name(),role:'switch',checked:!!w.view.getUint8(w.values[1])});
  });
  watch('prop_text_ex',w => { w.show(w.controls[0],{label:w.name(),action:false}); });
  watch('prop_enum_ex',w => { w.select(w.controls[0],w.name()); });
  watch('prop_color_ex color_picker',w => {
    if (color(w,w.controls[0],w.name(),w.values[1])) return 1;
  });
  watch('prop_float_ex prop_int_ex prop_vec_ex',w => {
    const vector = w.kind === 'prop_vec_ex';
    const opts = w.values.at(-1);
    const min = w.view.getFloat32(opts+4,true), max = w.view.getFloat32(opts+8,true);
    const suffix = w.title(opts+20);
    for (let i=0;i<(vector ? w.values[2] : 1);i++) {
      const field = w.values[1]+4*i;
      const value = w.kind === 'prop_int_ex' ? w.view.getInt32(field,true) : w.view.getFloat32(field,true);
      numberField(w,w.controls[i],w.name()+(vector ? ' '+'XYZW'[i] : ''),value,min,max,suffix);
    }
  });
  watch('scrub_ex',w => {
    const [,p,min,max,opts] = w.values;
    numberField(w,w.controls[0],w.name(),w.view.getFloat32(p,true),min,max,opts ? w.title(opts+12) : '');
  });
  watch('doc_tabs_ex',w => documents(w,tree));
  watch('log_view_ex',w => log(w,tree,abi));
  watch('menu_bar_menu_begin',w => {
    const label = w.name();
    if (w.choose(w.scope,0,{label,expanded:!!w.result,haspopup:'menu'})) core.web_open_menu(w.ui);
    if (w.result) tree.enter({role:'menu',label});
  });
  watch('menu_bar_menu_end',() => tree.leave(),{layout:false});
  watch('menu_item_ex',w => {
    const [,opts] = w.values;
    const checked = !!opts && !!w.view.getUint8(opts+14);
    const disabled = !!opts && !!w.view.getUint8(opts+13);
    const item = w.nodes.find(x => x.id);
    w.command(item,{label:w.name(),disabled,role:checked ? 'menuitemcheckbox' : 'menuitem',
      checked:checked || undefined,description:opts ? w.title(opts+8) || undefined : undefined});
  });
  watch('toolbar_button_ex toolbar_primary_ex',w => {
    const opts = w.values.at(-1);
    const toggle = opts && w.read(opts+16);
    const label = opts && (w.title(opts+4) || w.title(opts+8)) || caption(w.values[0]);
    w.show(w.controls[0],{label,pressed:toggle ? !!w.view.getUint8(toggle) : undefined});
  });
  watch('status_bar_text_ex status_bar_item_ex',w => {
    if (w.kind === 'status_bar_item_ex') w.show(w.controls[0],{label:w.name()});
    else tree.add({text:w.name()});
  });
  watch('status_bar_progress_ex',w => {
    const [value,opts] = w.values;
    tree.add({role:'progressbar',label:opts && w.title(opts+4) || 'Progress',
      min:0,max:1,value:opts && w.view.getUint8(opts+8) ? undefined : value});
  },{layout:false});
  let dock, closing;
  watch('dockspace_begin_ex',w => { dock = w.name(); },{layout:false});
  watch('dock_panel_begin_ex',w => {
    const [title,open] = w.values;
    const label = caption(title).split('###')[0];
    if (!w.view.getUint8(open)) {
      // The dock chooses the active tab before the panels are submitted.
      // Reflow once after the model confirms a close.
      if (closing === label) { core.cui_request_redraw(w.ui); closing = undefined; }
      return;
    }
    if (w.choose(dock,label,{label,pressed:!!w.result})) core.web_select_panel(w.ui,title);
    if (w.choose(dock,'close '+label,{label:'Close '+label})) {
      w.view.setUint8(open,0);
      closing = label;
    }
  },{layout:false});
}
