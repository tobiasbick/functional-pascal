// [Documentation](../../../docs/pascal/program-structure/compiler/web-widgets.md)

import {emoji} from './emoji.mjs';

// The DOM receives only the name and expected length of a verification code,
// and only the computed password score. Do not inspect their buffers or nodes.
export function fields(watch,tree,abi) {
  const {caption,state} = abi;
  emoji(watch,tree,abi);
  watch('otp_input',w => {
    tree.add({role:'textbox',secret:'code',label:w.name(),id:w.last,disabled:w.disabled,
      description:w.values[2]+' digits'});
  },{layout:false});
  watch('password_strength',w => {
    tree.add({role:'meter',label:'Password strength',min:0,max:4,value:w.result,
      valuetext:['Too short','Weak','Fair','Good','Strong'][w.result]});
  },{layout:false});
  watch('tag_input_ex',w => {
    const [key,buf,,opts] = w.values;
    const label = w.name(key,opts && w.title(opts+4));
    const tags = caption(buf).split(',').map(s => s.trim()).filter(Boolean);
    const remove = w.controls.filter(c => c.role !== 'textbox');
    tree.enter({role:'group',label,key:w.scope});
    for (const [i,tag] of tags.entries()) {
      if (remove[i]) w.show(remove[i],{label:'Remove '+tag,text:tag});
      else tree.add({text:tag});
    }
    w.show(w.controls.find(c => c.role === 'textbox'),{label,
      description:'Press Enter or comma to add a tag.'});
    tree.leave();
  });
  watch('money_input_ex',w => {
    const [key,,opts] = w.values;
    const label = w.name(key,opts && w.title(opts+4));
    const unit = opts && (w.title(opts+12) || w.title(opts+8));
    w.show(w.controls[0],{label,description:unit || undefined});
  });
  watch('shortcut_recorder_ex',w => {
    const [key,,opts] = w.values;
    const label = w.name(key,opts && w.title(opts+4));
    const [record,clear] = w.controls;
    if (record) w.command(record,{id:record.id,label,description:record.label || undefined});
    w.show(clear,{label:'Clear '+label});
  });
  watch('wheel_picker_ex',w => {
    const [,items,count,index] = w.values;
    if (!count) return;
    const value = w.read(index);
    w.show(w.controls[0],{role:'spinbutton',label:w.name(),action:false,min:0,max:count-1,value,
      valuetext:value<count ? w.title(items+4*value) : undefined});
  });
  watch('ruler_slider_ex',w => {
    const [,p,min,max] = w.values;
    w.show(w.controls[0],{role:'slider',label:w.name(),action:false,min,max,
      value:w.view.getFloat32(p,true),valuetext:w.nodes.filter(c => c.text).at(-1)?.text});
  });
  watch('histogram_slider_ex',w => {
    const [,,,low,high,min,max] = w.values;
    const p = state(w.ui,w.scope,4);
    const upper = p && w.read(p);
    const a = w.view.getFloat32(low,true), b = w.view.getFloat32(high,true);
    w.show(w.controls[0],{role:'slider',label:w.name(),action:false,
      value:upper ? b : a,min:upper ? a : min,max:upper ? max : b,
      valuetext:(upper ? 'Upper' : 'Lower')+' ('+Number(a.toPrecision(6))+' – '+Number(b.toPrecision(6))+')',
      description:'Space switches ends.'});
  });
  watch('multi_select_ex',w => {
    const [key,items,count,flags,opts] = w.values;
    const id = w.scope, popup = id ^ 0x3517;
    const label = w.name(key,opts && w.title(opts+4));
    const names = Array.from({length:count},(_,i) => w.title(items+4*i));
    const selected = i => !!w.view.getUint8(flags+i);
    const chosen = names.filter((_,i) => selected(i));
    const rows = w.popups.filter(x => x.popup === popup && x.id);
    const owner = w.show(w.controls[0],{role:'combobox',label,text:chosen.join(', '),
      expanded:!!rows.length,haspopup:'listbox'});
    for (const [i,c] of w.controls.slice(1).entries()) {
      if (i<chosen.length) w.show(c,{label:'Remove '+chosen[i]});
    }
    if (!rows.length) return;
    const search = rows[0].role === 'textbox' ? rows.shift() : undefined;
    if (search) w.show(search,{role:'searchbox',label:'Search '+label});
    const all = rows.shift();
    // CUI builds the header before processing a selection. Use the actual
    // action for this frame so its label and target ID always change together.
    w.show(all,{label:all?.label === 'Clear' ? 'Clear selection' : 'Select all'});
    const nav = state(w.ui,popup ^ 0x4e4156,4);
    const highlight = nav ? w.view.getInt32(nav,true) : -1;
    tree.enter({role:'listbox',label,owner,multiselectable:true});
    let next = 0;
    for (const [i,row] of rows.entries()) {
      const k = names.indexOf(row.label,next);
      if (k < 0) continue;
      w.command(row,{role:'option',text:names[k],selected:selected(k),active:highlight === i});
      next = k+1;
    }
    tree.leave();
  });
}
