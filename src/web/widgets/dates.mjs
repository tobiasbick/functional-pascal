// [Documentation](../../../docs/pascal/program-structure/compiler/web-widgets.md)

import {day,date,ordinal} from './calendar.mjs';

// Resolve adjacent months and leap days by the IDs CUI assigned to the
// submitted buttons. The painted day number alone is ambiguous.
function calendar(w,abi,rows,cal,range) {
  const {state,part,child} = abi;
  const p = state(w.ui,cal,16);
  if (!p) return;
  const value = w.values[1];
  const start = w.read(value) ? ordinal(w,value) : null;
  const end = range && w.read(value+12) ? ordinal(w,value+12) : start;
  const mode = range ? 0 : w.read(p+12);
  const keys = new Map();
  if (mode === 0) {
    const first = ordinal(w,p,true);
    const from = range ? first : first-((first+3)%7+7)%7;
    for (let i=0;i<(range ? 62 : 42);i++) {
      const n = from+i;
      const d = new Date(n*day);
      const key = d.getUTCFullYear()*10000+(d.getUTCMonth()+1)*100+d.getUTCDate();
      keys.set(part(cal,range ? n : key),n);
    }
  }
  let back = true;
  for (const row of rows) {
    if (!row.id) continue;
    const n = keys.get(row.id);
    if (n !== undefined) {
      w.show(row,{label:date(n),pressed:start !== null && n >= start && n <= end});
    } else if (range) {
      if (row.label) {
        if (!/^\d+$/.test(row.label)) w.command(row);
      } else {
        w.show(row,{label:back ? 'Previous month' : 'Next month'});
        back = false;
      }
    } else if (row.id === child(cal,'#title')) {
      w.show(row,{label:['Choose a month','Choose a year','Show days'][mode],description:row.label});
    } else if (row.id === child(cal,'#prev') || row.id === child(cal,'#next')) {
      const previous = row.id === child(cal,'#prev');
      w.show(row,{label:(previous ? 'Previous ' : 'Next ')+['month','year','12 years'][mode]});
    } else if (mode) {
      w.show(row,{label:mode === 1 ? row.label+' '+w.read(p) : row.label});
    }
  }
}

function time(w,tree,rows) {
  const [,hour,minute,opts] = w.values;
  const twelve = !!(opts && w.view.getUint8(opts+8));
  const step = (opts && w.read(opts+12)) || 5;
  const h = w.read(hour), m = w.read(minute);
  const buttons = rows.filter(c => c.id && c.label);
  let index = 0;
  function choices(label,count,value) {
    tree.enter({role:'radiogroup',label});
    for (let i=0;i<count;i++) {
      const row = buttons[index++];
      if (row) w.command(row,{role:'radio',checked:i === value});
    }
    tree.leave();
  }
  choices('Hour',twelve ? 12 : 24,twelve ? h%12 : h);
  choices('Minute',Math.ceil(60/step),m/step);
  if (twelve) choices('Period',2,h >= 12 ? 1 : 0);
}

// Offer the native hour/minute mode buttons and one keyboard slider per
// hand. Write a change into this call's proposal, never a retained pointer.
function dial(w,tree,{state}) {
  const p = state(w.ui,w.scope,4);
  tree.enter({role:'group',label:w.name(),key:w.scope});
  let changed = false;
  for (const [i,label] of ['Hours','Minutes'].entries()) {
    const dest = w.values[1+i];
    const value = w.read(dest);
    w.show(w.controls[i],{label:'Set '+label.toLowerCase(),text:String(value),pressed:!!p && w.read(p) === i});
    const next = w.range(w.scope,i,{label,value,min:0,max:i ? 59 : 23},1);
    if (next !== undefined) {
      w.view.setInt32(dest,next,true);
      changed = true;
    }
  }
  tree.leave();
  if (changed) return 1;
}

// Mirror just the open calendar or time list, retaining the native popup ID.
export function dates(watch,tree,abi) {
  watch('date_picker_ex date_range_picker_ex time_picker_ex',w => {
    const clock = w.kind === 'time_picker_ex';
    const range = w.kind === 'date_range_picker_ex';
    const opts = w.values.at(-1);
    const label = w.name(w.values[0],opts && w.title(opts+4));
    const popup = w.scope ^ (clock ? 0x7177 : range ? 0xda7f : 0xda7e);
    const rows = w.popups.filter(c => c.popup === popup);
    const trigger = w.controls[0];
    const owner = w.show(trigger,{label,expanded:!!rows.length,haspopup:'dialog',
      description:trigger?.label});
    if (!rows.length || !owner) return;
    tree.enter({role:'dialog',owner,label,key:popup});
    if (clock) time(w,tree,rows);
    else calendar(w,abi,rows,abi.popupChild(w.ui,popup,range ? '#rcal' : '#cal'),range);
    tree.leave();
  });
  watch('range_calendar',w => {
    tree.enter({role:'group',key:w.scope,label:w.name()});
    calendar(w,abi,w.nodes,w.scope,true);
    tree.leave();
  });
  watch('time_dial',w => dial(w,tree,abi));
}
