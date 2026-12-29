// [Documentation](../../../docs/pascal/program-structure/compiler/web-widgets.md)

// The same scoped CUI IDs drive both keyboard navigation and assistive activation.
export function choices(imports,tree,{core,caption,label,part,state}) {
  let choice;
  // Rating stars have no CUI keyboard targets. Submit an accessible choice through
  // the same in/out value as a click, only while the matching control is enabled.
  for (const kind of ['tabs','segmented','rating','radio_cards','toggle_group']) {
    const rating = kind === 'rating', tabs = kind === 'tabs';
    const cards = kind === 'radio_cards', toggle = kind === 'toggle_group';
    const name = 'cui_' + kind + (rating ? '' : '_ex');
    imports[name] = (ui,key,items,count,...args) => {
      const id = core.cui_make_id(ui,key);
      let result = core[name](ui,key,items,count,...args);
      const view = new DataView(core.memory.buffer);
      if (rating && choice?.kind === kind && choice.id === id && choice.index < count && !core.cui_is_disabled(ui)) {
        const value = choice.index+1;
        view.setInt32(items,view.getInt32(items,true) === value ? 0 : value,true);
        result = 1;
        choice = undefined;
      }
      const selected = toggle ? -1 : view.getInt32(rating ? items : args[0],true) - (rating ? 1 : 0);
      const multiple = toggle && !(args[1] && view.getUint8(args[1]+8));
      tree.enter({role:tabs ? 'tablist' : multiple ? 'group' : 'radiogroup',label:label(kind,key,id),key:id});
      for (let i=0;i<Math.min(count,rating ? 16 : 32);i++) {
        const address = items+(cards ? 16 : 4)*i;
        const title = rating ? String(i+1) : caption(view.getUint32(address,true));
        const item = {role:tabs ? 'tab' : multiple ? 'button' : 'radio',id:part(id,i),action:true,
          label:title,disabled:!!core.cui_is_disabled(ui)};
        if (tabs) item.selected = i === selected;
        else if (multiple) item.pressed = !!view.getUint8(args[0]+i);
        else if (toggle) item.checked = !!view.getUint8(args[0]+i);
        else item.checked = i === selected;
        if (cards) item.description = caption(view.getUint32(address+4,true)) || undefined;
        if (rating) {
          // A star has a stable DOM identity, but is not a native focus
          // target. Keep the keyboard on the current radio after an arrow.
          item.key = item.id;
          delete item.id;
          item.choose = () => { choice = {kind,id,index:i}; };
        }
        tree.add(item);
      }
      tree.leave();
      return result;
    };
  }
  imports.cui_select_ex = (ui,key,items,count,index,opts) => {
    const id = core.cui_make_id(ui,key);
    let result = core.cui_select_ex(ui,key,items,count,index,opts);
    const popup = id ^ 0x5e1e;
    const p = core.cui__popup_get(ui,popup,0);
    let view = new DataView(core.memory.buffer);
    const disabled = !!core.cui_is_disabled(ui) || (!!opts && !!view.getUint8(opts+17));
    const search = opts && view.getUint8(opts+16) && state(ui,id,104);
    const visible = pointer => !search || core.cui__contains_ci(pointer,search+8);
    if (choice?.kind === 'select' && choice.id === id && choice.index < count && !disabled && p && view.getUint8(p+32)) {
      const pointer = view.getUint32(items+choice.index*4,true);
      if (visible(pointer) && caption(pointer) === choice.title) {
        if (choice.index !== view.getInt32(index,true)) result = 1;
        view.setInt32(index,choice.index,true);
        core.cui__popup_set(ui,popup,0);
        core.cui_focus_id(ui,id);
        view = new DataView(core.memory.buffer);
      }
      choice = undefined;
    }
    const current = view.getInt32(index,true);
    const title = opts && caption(view.getUint32(opts+4,true));
    const selected = current >= 0 && current < count ? caption(view.getUint32(items+4*current,true)) :
      opts ? caption(view.getUint32(opts+8,true)) : '';
    const expanded = !!p && !!view.getUint8(p+32);
    const item = {id,role:'combobox',action:true,expanded,haspopup:'listbox',
      label:label('select',key,id,title),text:selected,
      disabled};
    tree.add(item);
    if (expanded) {
      // Read the same filtered order and highlight as CUI. Do not copy the query into the DOM.
      const nav = state(ui,popup ^ 0x4e4156,4);
      const highlight = nav ? view.getInt32(nav,true) : -1;
      let shown = 0;
      tree.enter({role:'listbox',label:item.label,owner:item});
      for (let i=0;i<count;i++) {
        const pointer = view.getUint32(items+4*i,true);
        if (!visible(pointer)) continue;
        const title = caption(pointer);
        tree.add({role:'option',key:'choice'+i,text:title,selected:current === i,
          active:shown++ === highlight,disabled,choose:() => { choice = {kind:'select',id,index:i,title}; }});
      }
      tree.leave();
    }
    return result;
  };
  imports.cui_range_slider = (ui,key,low,high,min,max) => {
    const id = core.cui_make_id(ui,key);
    const result = core.cui_range_slider(ui,key,low,high,min,max);
    const data = state(ui,id,4);
    const view = new DataView(core.memory.buffer);
    const upper = data && view.getInt32(data,true);
    const a = view.getFloat32(low,true), b = view.getFloat32(high,true);
    const track = core.cui_last_id(ui);
    tree.add({role:'slider',id:track,label:label('range',key,track),
      min:upper ? a : min,max:upper ? max : b,value:upper ? b : a,
      valuetext:(upper ? 'Upper' : 'Lower') + ' (' + Number(a.toPrecision(6)) + ' – ' + Number(b.toPrecision(6)) + ')',
      description:'Space switches ends.',disabled:!!core.cui_is_disabled(ui)});
    return result;
  };
  imports.cui_number_ex = (ui,key,value,min,max,opts) => {
    const id = core.cui_make_id(ui,key);
    const result = core.cui_number_ex(ui,key,value,min,max,opts);
    const view = new DataView(core.memory.buffer);
    tree.add({role:'spinbutton',id,min,max,value:view.getFloat64(value,true),
      label:label('number',key,id,opts && caption(view.getUint32(opts+4,true))),
      disabled:!!core.cui_is_disabled(ui) || (!!opts && !!view.getUint8(opts+20))});
    return result;
  };
  for (const kind of ['accordion','link','list_item']) {
    const name = 'cui_' + kind + ({accordion:'_begin',link:'',list_item:'_ex'})[kind];
    imports[name] = (ui,key,...args) => {
      const base = core.cui_make_id(ui,key);
      const result = core[name](ui,key,...args);
      const id = kind === 'accordion' ? base ^ 0xacc00006 : core.cui_last_id(ui);
      const item = {role:kind === 'link' ? 'link' : 'button',label:label(kind,key,id),
        id,action:true,disabled:!!core.cui_is_disabled(ui)};
      const view = new DataView(core.memory.buffer);
      if (kind === 'accordion') item.expanded = !!view.getUint8(args[0]);
      if (kind === 'list_item' && args[0]) {
        item.pressed = !!view.getUint8(args[0]+16);
        const info = [8,12].map(offset => caption(view.getUint32(args[0]+offset,true)));
        item.description = info.filter(Boolean).join(', ') || undefined;
      }
      tree.add(item);
      return result;
    };
  }
  return () => { choice = undefined; };
}
