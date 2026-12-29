// [Documentation](../../../docs/pascal/program-structure/compiler/web-widgets.md)

// Match only control IDs and row flags. The two editable buffers in each
// cui_kv_pair, including masked values, never participate in accessible names.
function pairs(w,tree) {
  const [,rows,count,capacity,opts] = w.values;
  const readonly = !!w.view.getUint8(opts+14);
  const size = Math.min(w.read(count),capacity);
  tree.enter({role:'group',label:w.name(),key:w.scope});
  let cursor = 0;
  for (let i=0;i<capacity && cursor<w.controls.length;i++) {
    const end = w.controls.findIndex((x,k) => k>cursor+2 && x.role === 'textbox');
    const next = end < 0 ? w.controls.length : end-1;
    const [toggle,key,value,...buttons] = w.controls.slice(cursor,next);
    cursor = next;
    const suffix = ', row '+(i+1);
    const row = rows+i*322;
    const secret = i<size && !!w.view.getUint8(row+321);
    tree.enter({role:'group',label:i<size ? 'Row '+(i+1) : 'New pair',key:i+1});
    w.show(toggle,{role:'checkbox',label:'Enabled'+suffix,checked:i<size && !!w.view.getUint8(row+320)});
    w.show(key,{label:'Key'+suffix,readonly});
    w.show(value,{label:'Value'+suffix,readonly,description:secret ? 'Secret' : undefined});
    if (buttons.length > (readonly ? 1 : 2)) w.show(buttons.shift(),{label:'Toggle visibility'+suffix});
    w.show(buttons[0],{label:'Secret'+suffix,pressed:secret});
    if (!readonly) w.show(buttons[1],{label:'Remove'+suffix});
    tree.leave();
  }
  tree.leave();
}

// CUI uses one nested ID scope per query group and per condition. In a narrow
// window the delete button precedes the operand. Match editors by scoped ID.
function query(w,tree,{part,child}) {
  const [, , ,rows,count,capacity,opts] = w.values;
  const readonly = !!w.view.getUint8(opts+16);
  const controls = new Map(w.controls.map(x => [x.id,x]));
  const parents = [w.scope];
  const joins = new Map(), fields = new Map();
  let conditions = 0;
  for (let i=0;i<Math.min(capacity,w.read(count));i++) {
    const p = rows+80*i;
    const depth = w.read(p);
    if (depth >= parents.length) break;
    const id = part(parents[depth],i);
    if (w.view.getUint8(p+4)) {
      parents[depth+1] = id;
      const any = !!w.view.getUint8(p+5);
      const group = child(id,'join');
      joins.set(part(group,0),!any);
      joins.set(part(group,1),any);
      if (readonly) tree.add({label:any ? 'Match any' : 'Match all'});
    } else {
      conditions++;
      for (const [name,tag] of [['Field','field'],['Operator','op'],['Value','value']]) {
        const control = controls.get(child(id,tag));
        if (control) fields.set(control.id,{name,index:conditions});
      }
    }
  }
  let group = 0, condition = 0;
  for (const c of w.controls) {
    if (joins.has(c.id)) {
      if (c.label === 'All') { group++; condition = 0; }
      w.show(c,{pressed:joins.get(c.id),label:'Match '+c.label.toLowerCase()+', group '+group});
    } else if (fields.has(c.id)) {
      const {name,index} = fields.get(c.id);
      condition = index;
      const label = name+', condition '+index;
      if (c.role === 'textbox') w.show(c,{label,readonly});
      else w.select(c,label);
    } else if (c.label === 'Condition' || c.label === 'Group') {
      w.show(c,{label:'Add '+c.label.toLowerCase()});
    } else if (!c.label) {
      w.show(c,{label:condition ? 'Remove condition '+condition : 'Remove group '+group});
    }
  }
}

// The picker owns a parsed schedule. Read its selection, never the editable
// cron string or the matching text of the regex tester.
function schedule(w,tree,{state}) {
  const s = state(w.ui,w.scope ^ 0x5c4e,35);
  if (!s) return;
  const mode = w.read(s+4);
  tree.enter({role:'radiogroup',label:w.name(),key:w.scope});
  for (let i=0;i<6;i++) w.show(w.controls[i],{role:'radio',checked:i === mode});
  tree.leave();
  const names = ['Every','Minute','Time','Time','Day','Cron expression'];
  for (let i=6;i<w.controls.length;i++) {
    const c = w.controls[i];
    if (mode === 3 && i<13) w.show(c,{pressed:!!w.view.getUint8(s+28+i-6)});
    else w.show(c,{label:c.label && c.role !== 'textbox' ? c.label : names[mode]});
  }
  const status = w.nodes.find(x => x.text === 'Not a valid schedule');
  if (status) tree.add({role:'status',text:status.text});
}

function features(w,tree,{state,child,part}) {
  const [,rows,count,labels,envs] = w.values;
  const s = state(w.ui,w.scope ^ 0xf1a6,104);
  const selected = s ? w.read(s+100) : 0;
  const controls = new Map(w.controls.map((x,i) => [x.id,i]));
  w.show(w.controls[0],{label:'Filter flags'});
  for (let e=0;e<envs;e++) {
    const c = w.controls[1+e];
    if (c?.id === part(child(w.scope,'env'),e)) w.show(c,{pressed:e === selected});
  }
  for (let i=0;i<count;i++) {
    const row = rows+48*i;
    for (let e=0;e<envs;e++) {
      const id = child(part(part(w.scope,i),e),'##on') ^ 0x5d17c002;
      const pos = controls.get(id);
      if (pos == null) continue;
      const label = w.title(row)+', '+w.title(labels+4*e);
      const checked = !!w.view.getUint8(row+8+e);
      w.show(w.controls[pos],{role:'switch',label,checked,description:w.title(row+4) || undefined});
      const share = w.controls[pos+1];
      if (checked && share?.label.endsWith('%')) w.show(share,{label:'Share '+label+', '+share.label});
    }
  }
  for (const c of w.popups.filter(x => x.focusable)) {
    if (c.label) w.show(c);
    else w.show(c,{label:'Share of users',role:'slider',action:false,
      min:1,max:100,value:s ? Math.round(w.view.getFloat32(s+104,true)) : 0});
  }
}

function endpoints(w,tree,{state,part}) {
  const [,rows,count] = w.values;
  const current = w.view.getInt32(w.output,true);
  const s = state(w.ui,w.scope ^ 0xa91e,104+512);
  const ids = new Map();
  for (let i=0;i<count;i++) ids.set(part(w.scope ^ 0xa9e0,i),i);
  for (const c of w.nodes) {
    if (!c.id) continue;
    if (c.id === (w.scope ^ 0xa91f)) w.show(c,{action:false,role:'group',label:w.name()});
    else if (c.focusable) w.show(c,{label:c.label || 'Try request'});
    else if (ids.has(c.id)) {
      const i = ids.get(c.id);
      const row = rows+28*i;
      w.command(c,{label:w.title(row)+' '+w.title(row+4),description:w.title(row+8),
        pressed:i === current,expanded:i<512 && !!s ? !!w.view.getUint8(s+104+i) : undefined});
    } else if (c.label) w.command(c);
  }
}

// Expose the editable rows and nested commands submitted by developer tools.
export function developer(watch,tree,abi) {
  watch('kv_editor_ex',w => pairs(w,tree));
  watch('query_builder_ex',w => {
    tree.enter({role:'group',key:w.scope,label:w.name()});
    query(w,tree,abi);
    tree.leave();
  });
  watch('request_bar_ex',w => {
    const [method,url,send] = w.controls;
    w.select(method,'HTTP method');
    w.show(url,{label:'Request address'});
    w.show(send,{label:w.view.getUint8(w.values[4]+12) ? 'Cancel' : 'Send'});
  });
  watch('regex_tester_ex',w => {
    const flags = w.read(w.read(w.values[5]+16));
    w.show(w.controls[0],{label:'Pattern'});
    ['Ignore case','Multiline','Dot matches newlines'].forEach((label,i) =>
      w.show(w.controls[i+1],{label,pressed:!!(flags & (1<<i))}));
    w.show(w.controls[4],{label:'Test text',role:'textbox',multiline:true,action:false});
    const matches = w.read(w.output+4);
    tree.add({role:'status',text:w.view.getUint8(w.output) ?
      matches+(matches === 1 ? ' match' : ' matches') : 'Invalid pattern'});
  });
  watch('schedule_picker_ex',w => schedule(w,tree,abi));
  watch('feature_flags_ex',w => features(w,tree,abi));
  watch('api_explorer_ex',w => endpoints(w,tree,abi));
}
