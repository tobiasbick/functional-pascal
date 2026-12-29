// [Documentation](../../../docs/pascal/program-structure/compiler/web-widgets.md)

import {day,date,ordinal} from './calendar.mjs';

function clock(value) {
  const minutes = Math.round(value*60);
  return Math.floor(minutes/60)+':'+String(minutes%60).padStart(2,'0');
}

function month(w,tree,{core}) {
  const [,shown,events,count,opts] = w.values;
  const [today,previous,next,grid] = w.controls;
  if (!grid) return;
  const first = ordinal(w,shown,true);
  const start = first-((first+3-w.read(opts+8))%7+7)%7;
  const end = new Date(first*day);
  end.setUTCMonth(end.getUTCMonth()+1);
  const rows = Math.ceil((end.getTime()/day-start)/7);
  const selected = w.read(opts+4);
  const current = w.read(selected) ? ordinal(w,selected) : null;
  const now = w.read(opts+28) ? ordinal(w,opts+28) : null;
  const focusId = grid.id;
  w.show(today);
  w.show(previous,{label:'Previous month'});
  w.show(next,{label:'Next month'});
  tree.enter({...grid,role:'grid',label:w.name(),action:false,rowcount:rows,colcount:7,
    description:w.nodes.find(x => x.text)?.text});
  for (let r=0;r<rows;r++) {
    tree.enter({role:'row',rowindex:r+1,key:r+1});
    for (let c=0;c<7;c++) {
      const n = start+7*r+c;
      const label = date(n);
      if (w.choose(w.scope,n,{role:'gridcell',label,text:label,colindex:c+1,focusId,
        selected:n === current,active:n === current,current:n === now ? 'date' : undefined,
        disabled:n < -719162 || n > 2932896})) {
        core.web_pick_day(w.ui,w.scope,n,shown,opts,w.output);
      }
    }
    tree.leave();
  }
  tree.leave();
  const visible = [];
  for (let i=0;i<count;i++) {
    const p = events+40*i;
    const a = ordinal(w,p+4), b = w.read(p+16) ? ordinal(w,p+16) : a;
    if (a<start+rows*7 && Math.max(a,b)>=start) visible.push(i);
  }
  if (!visible.length) return;
  w.page(visible.length,k => {
    const i = visible[k], p = events+40*i, label = w.title(p);
    const n = ordinal(w,p+4);
    const details = w.view.getUint8(p+32) ? 'All day' : clock(w.view.getFloat32(p+28,true));
    if (w.choose(w.scope,'event'+i,{label,description:date(n)+' '+details,focusId}))
      w.view.setInt32(w.output,i,true);
    if (!w.view.getUint8(opts+40) || n<start) return;
    const move = w.range(w.scope,i,{label:'Move '+label,value:n-start+1,min:1,max:rows*7,valuetext:date(n)},1);
    if (move != null) {
      w.view.setInt32(w.output+8,i,true);
      w.view.setInt32(w.output+12,move-1+start-n,true);
    }
  },{key:'events'+w.scope,label:'Appointments'});
}

function tasks(w,tree,{part}) {
  const week = w.kind === 'week_calendar_ex';
  const [,a,b,c] = w.values;
  const [list,count,origin] = week ? [b,c,a] : [a,b,c];
  const options = w.values.at(-1), readonly = !!w.view.getUint8(options+24);
  const first = ordinal(w,origin);
  const fields = new Map(w.controls.map(x => [x.id,x]));
  tree.enter({role:'group',label:w.name(),key:w.scope});
  for (let i=0;i<count;i++) {
    const item = fields.get(part(w.scope ^ (week ? 0xe7 : 0x6a7),i));
    if (!item) continue;
    const p = list+i*(week ? 24 : 36);
    const a = w.view.getInt32(p+8,true);
    const label = w.title(p);
    const description = [date(first+a)];
    if (week) description.push(clock(w.view.getFloat32(p+12,true))+'–'+clock(w.view.getFloat32(p+16,true)));
    else if (w.view.getUint8(p+28)) description.push('Milestone');
    else {
      description.push('through '+date(first+w.view.getInt32(p+12,true)-1));
      description.push(Math.round(100*w.view.getFloat32(p+16,true))+'%');
    }
    if (w.title(p+4)) description.push(w.title(p+4));
    if (readonly) description.push('Read only');
    const keyshortcuts = week ? 'ArrowLeft ArrowRight ArrowUp ArrowDown Shift+ArrowUp Shift+ArrowDown' :
      'ArrowLeft ArrowRight Shift+ArrowLeft Shift+ArrowRight';
    w.show(item,{label,description:description.join(', '),keyshortcuts:readonly ? undefined : keyshortcuts});
  }
  tree.leave();
}

// A card can contain ordinary widgets. Keep those children separate from
// the Open button. Use the first public caption as its accessible name.
function board(watch,tree,{core,caption}) {
  const boards = [];
  watch('kanban_begin',w => {
    const label = caption(w.values[0]).split('###')[0];
    boards.push({label});
    tree.enter({role:'group',label});
  },{layout:false});
  watch('kanban_column_begin_ex',w => {
    const current = boards.at(-1);
    current.lane = caption(w.values[0]);
    const limit = w.read(w.values[2]+8);
    tree.enter({role:'group',label:current.lane,description:w.values[1]+(limit ? ' of '+limit : '')+' cards'});
    w.show(w.controls[0],{label:'Add card to '+current.lane});
  });
  watch('kanban_card_begin',w => {
    const current = boards.at(-1);
    const id = w.values[0];
    const held = core.web_lifted_card(w.ui) === id && id>=0;
    current.card = {role:'group',key:'card'+id};
    tree.enter(current.card);
    current.action = w.show(w.controls[0],{label:'Card '+id,pressed:held,
      keyshortcuts:'Space ArrowLeft ArrowRight ArrowUp ArrowDown Enter Escape'});
  });
  watch('kanban_card_end',() => {
    const {card,action} = boards.at(-1);
    const first = card.children.find(x => x !== action && !x.role && (x.text || x.label));
    if (action && first) action.label = 'Open '+(first.text || first.label);
    tree.leave();
  },{layout:false});
  watch('kanban_column_end',w => {
    const position = core.web_card_position(w.ui);
    if (position>=0) tree.add({role:'status',text:boards.at(-1).lane+', position '+(position+1)});
    tree.leave();
  },{layout:false});
  watch('kanban_end',() => { boards.pop(); tree.leave(); },{layout:false});
}

// Preserve CUI's keyboard handling for events, tasks, cards and selected dates.
export function planning(watch,tree,abi) {
  watch('month_calendar_ex',w => month(w,tree,abi));
  watch('week_calendar_ex gantt_ex',w => tasks(w,tree,abi));
  board(watch,tree,abi);
}
