// [Documentation](../../../docs/pascal/program-structure/compiler/web-widgets.md)

const jobs = ['Pending','Running','Passed','Failed','Skipped','Canceled'];

// CUI submits only visible rows of a virtual list. Keep the native list ID
// for Home, End and Enter. A row command uses the matching click count.
function lists(w,tree,{core,part,state}) {
  const tests = w.kind === 'test_explorer_ex';
  const [,data,count] = w.values;
  const id = w.scope;
  const mask = state(w.ui,id ^ (tests ? 0x7e51 : 0x9b0b),5);
  const items = new Map(w.nodes.filter(x => x.id).map(x => [x.id,x]));
  const list = items.get(id ^ (tests ? 0x7e50 : 0xb0b5));
  const selected = w.view.getInt32(w.output,true);
  const labels = tests ? ['Passed','Failed','Skipped'] : [];
  tree.enter({role:'group',label:w.name(),key:id});
  if (tests) w.show(w.controls[0],{label:'Run all'});
  for (let i=0;i<(tests ? 3 : 4);i++) {
    const c = w.controls[i+(tests ? 1 : 0)];
    if (c) w.show(c,{label:tests ? labels[i]+' '+c.label : c.label,pressed:!!mask && !!w.view.getUint8(mask+1+i)});
  }
  w.show(w.controls[4]);
  if (list) tree.enter({...list,action:false,role:'group',label:w.name()+' list'});
  const rows = new Map();
  for (let i=0;i<count;i++) {
    const key = tests ? id ^ Math.imul(0x9e3779b1,
      core.cui__hash_str(w.read(data+i*20),Math.imul(i,2654435761)+0x7e57)) : part(id ^ 0x9d1a,i);
    if (items.has(key)) rows.set(key,i);
  }
  for (const c of w.nodes) {
    if (!c.id || c.focusable || !c.label) continue;
    const i = rows.get(c.id);
    if (i == null) {
      if (!tests) w.command(c);
      continue;
    }
    const p = data+i*(tests ? 20 : 28);
    const label = w.title(p+(tests ? 0 : 4));
    const suite = tests && i+1<count && w.read(p+24)>w.read(p+4);
    const description = tests ? jobs[w.read(p+8)] : w.title(p+8)+' '+w.read(p+12)+':'+w.read(p+16);
    w.command(c,{label:(suite ? 'Toggle ' : 'Open ')+label,pressed:i === selected,description,
      active:i === selected},2);
    // The run icon is otherwise only visible on hover or selection.
    if (tests && w.choose(id,i,{label:'Run '+label})) w.view.setInt32(w.output+8,i,true);
  }
  if (list) tree.leave();
  tree.leave();
}

function network(w,tree,{part}) {
  const history = w.kind === 'commit_graph_ex';
  const [,data,count,opts] = w.values;
  const selected = w.view.getInt32(w.read(opts+16),true);
  const items = new Map(w.nodes.map(x => [x.id,x]));
  const list = w.controls[0];
  tree.enter({...list,role:'listbox',label:w.name(),action:false});
  for (let i=0;i<count;i++) {
    const id = part(w.scope ^ (history ? 0xc0de : 0x3ef1),i);
    const c = items.get(id);
    if (!c) continue;
    const p = data+i*(history ? 28 : 56);
    const label = w.title(p+(history ? 4 : 0));
    w.command(c,{role:'option',label,text:label,description:c.label,active:i === selected,selected:i === selected});
  }
  tree.leave();
}

function health(w,tree,{part}) {
  const [,services,count,opts] = w.values;
  const last = new Date(0);
  last.setUTCFullYear(w.read(opts+12),w.read(opts+16)-1,w.read(opts+20));
  for (let i=0;i<count;i++) {
    const row = services+i*12;
    const days = w.read(row+8);
    const id = part(w.scope,i);
    w.page(days,j => {
      const value = w.view.getFloat32(w.read(row+4)+j*4,true);
      const date = new Date(last.getTime()-(days-1-j)*86400000).toISOString().slice(0,10);
      const label = date+', '+(value < 0 ? 'No data' : Number((value*100).toFixed(2))+'%');
      if (w.choose(id,j,{label})) {
        w.view.setInt32(w.output,i,true);
        w.view.setInt32(w.output+4,j,true);
      }
    },{key:id,label:w.title(row)});
  }
}

function histogram(w) {
  const [,start,step,count,layers,n,lo,hi] = w.values;
  const first = w.view.getFloat64(lo,true), last = w.view.getFloat64(hi,true);
  function range(a,b) {
    if (a === first && b === last) return;
    w.view.setFloat64(lo,a,true);
    w.view.setFloat64(hi,b,true);
    w.view.setUint8(w.output,1);
  }
  w.page(count,i => {
    const values = [];
    for (let j=0;j<n;j++) {
      const p = layers+12*j;
      values.push(w.title(p)+' '+w.view.getFloat32(w.read(p+4)+i*4,true));
    }
    const a = start+step*i, b = start+step*(i+1);
    const pressed = first <= a && last >= b;
    if (w.choose(w.scope,i,{label:'Bucket '+(i+1)+', '+values.join(', '),pressed,description:a+'–'+b})) {
      if (pressed) range(0,0);
      else range(a,b);
    }
  });
  if (last>first) {
    const a = w.range(w.scope,'start',{label:'First bucket',min:1,max:Math.round((last-start)/step),
      value:1+Math.round((first-start)/step)},1);
    const b = w.range(w.scope,'end',{label:'Last bucket',max:count,min:1+Math.round((first-start)/step),
      value:Math.round((last-start)/step)},1);
    if (a != null) range(start+(a-1)*step,last);
    if (b != null) range(first,start+b*step);
  }
}

function timeline(w,tree) {
  const [,lanes,n,spans,count,,selected,opts] = w.values;
  const current = w.view.getInt32(selected,true);
  for (let i=0;i<n;i++) {
    const row = lanes+8*i;
    const collapsed = !!w.view.getUint8(row+4);
    if (w.choose(w.scope,'lane'+i,{label:w.title(row),expanded:!collapsed})) w.view.setUint8(row+4,!collapsed);
  }
  w.page(count,i => {
    const p = spans+40*i;
    const lane = lanes+8*w.read(p+24);
    if (w.view.getUint8(lane+4)) return;
    const a = w.view.getFloat64(p+8,true), b = w.view.getFloat64(p+16,true);
    if (w.choose(w.scope,i,{label:w.title(p),pressed:i === current,focusId:w.scope,
      description:w.title(lane)+', '+a+'–'+b})) w.view.setInt32(selected,i,true);
  },{id:w.scope});
  const markers = w.read(opts+20);
  for (let i=0;i<w.read(opts+24);i++) {
    const p = markers+24*i;
    tree.add({text:w.title(p)+' '+w.view.getFloat64(p+8,true)});
  }
}

// Describe CUI development lists, diagrams and timelines.
export function diagnostics(watch,tree,abi) {
  watch('test_explorer_ex problems_ex',w => lists(w,tree,abi));
  watch('stack_trace_ex',w => {
    for (const c of w.nodes) {
      if (c.text) tree.add({text:c.text});
      else if (c.focusable) w.show(c,{label:c.label || 'Copy stack trace'});
    }
  });
  watch('coverage_ex',w => {
    tree.enter({role:'group',label:w.name(),key:w.scope});
    for (const c of w.nodes) {
      if (c.focusable) w.show(c,{role:'group',action:false,label:w.name()+' files'});
      else if (c.id && c.label) w.command(c,{},2);
    }
    tree.leave();
  });
  watch('blame_ex',w => {
    const [,,owners,count,revisions] = w.values;
    const items = new Map(w.nodes.map(x => [x.id,x]));
    let previous = -1;
    for (let i=0;i<count;i++) {
      const index = w.read(owners+4*i);
      const c = items.get(abi.part(w.scope ^ 0xb1a4,i) ^ 6);
      if (!c || previous === index) continue;
      const p = revisions+24*index;
      w.command(c,{label:w.title(p)+' '+w.title(p+8),description:w.title(p+4)});
      previous = index;
    }
  });
  watch('uptime_ex',w => health(w,tree,abi),{layout:false});
  watch('time_histogram_ex',histogram,{layout:false});
  watch('keymap_ex',w => {
    const [,items,count,opts] = w.values;
    const mods = w.read(w.read(opts+20));
    const sets = [0,2,1,4,3];
    for (let i=0;i<sets.length;i++) w.show(w.controls[i],{pressed:mods === sets[i]});
    for (let i=0;i<count;i++) {
      const p = items+16*i, code = w.read(p+4);
      if (w.read(p) !== mods || !code) continue;
      const key = abi.caption(abi.core.cui_key_name(code));
      if (key && w.choose(w.scope,i,{label:key+' '+w.title(p+8)})) w.view.setInt32(w.output,code,true);
    }
  });
  watch('trace_view_ex',w => timeline(w,tree),{layout:false});
  watch('waterfall_ex commit_graph_ex',w => network(w,tree,abi));
  watch('graph_view_ex',w => {
    const [,nodes,count,,,opts] = w.values;
    const selected = w.read(opts+20);
    const current = w.view.getInt32(selected,true);
    w.page(count,i => {
      const p = nodes+12*i;
      if (w.choose(w.scope,i,{label:w.title(p),description:w.title(p+4) || undefined,
        pressed:current === i,focusId:w.scope})) w.view.setInt32(selected,i,true);
    },{id:w.scope});
  },{layout:false});
  watch('pipeline_ex',w => {
    const [,stages,,rows,count,opts] = w.values;
    const current = w.view.getInt32(w.read(opts+12),true);
    const items = new Map(w.controls.map(x => [x.id,x]));
    for (let i=0;i<count;i++) {
      const p = rows+20*i;
      const stage = w.title(stages+w.read(p+4)*4);
      const item = items.get(abi.part(w.scope ^ 0x70b5,i));
      w.show(item,{label:w.title(p),description:stage+', '+jobs[w.read(p+8)],pressed:i === current});
    }
  });
}
