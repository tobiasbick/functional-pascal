// [Documentation](../../../docs/pascal/program-structure/compiler/web-widgets.md)

import {color,numberField} from './properties.mjs';

// Each handle already has a CUI keyboard target. Keep the target when the
// handle moves. The native fields edit the selected point and its tangents.
function points(w,tree,{core,part}) {
  const gradient = w.kind === 'gradient_editor_ex';
  const [,rows,count,capacity,opts] = w.values;
  const n = Math.min(capacity,w.read(count));
  const selected = w.read(opts+(gradient ? 16 : 48));
  const index = w.view.getInt32(selected,true);
  const x = p => w.view.getFloat32(p,true);
  const size = gradient ? 8 : 28;
  const lower = gradient ? 0 : x(opts+4), upper = gradient ? 1 : x(opts+8);
  const name = gradient ? 'stop' : 'key';
  const id = w.scope ^ (gradient ? 0x6a57 : 0xc0e7);
  const handles = new Set();
  for (let i=0;i<n;i++) handles.add(part(id,i));
  const fields = w.controls.filter(c => !handles.has(c.id));
  const select = i => {
    w.view.setInt32(selected,i,true);
    w.view.setInt32(w.output+12,i,true);
  };
  w.page(n,i => {
    const p = rows+i*size;
    const target = part(id,i);
    const label = (gradient ? 'Stop ' : 'Key ')+(i+1);
    const description = gradient ? Number((x(p)*100).toPrecision(6))+'%' :
      'X '+Number(x(p).toPrecision(6))+', Y '+Number(x(p+4).toPrecision(6));
    if (w.choose(w.scope,i,{id:target,label,description,pressed:i === index})) select(i);
  });

  // Offer a deterministic insertion point without a mouse. The new point
  // starts halfway along the largest free interval and remains editable.
  if (n<capacity) {
    let a = lower, gap = 0, at = lower;
    for (let i=0;i<=n;i++) {
      const b = i<n ? Math.max(lower,Math.min(upper,x(rows+size*i))) : upper;
      if (b-a>gap) { gap = b-a; at = a+gap/2; }
      a = b;
    }
    if (w.choose(w.scope,'add',{label:'Add '+name,description:'At '+Number(at.toPrecision(6))})) {
      const i = gradient ? core.web_gradient_insert(rows,n,capacity,at) :
        core.web_curve_insert(rows,n,capacity,at,opts);
      if (i>=0) {
        select(i);
        w.view.setInt32(count,n+1,true);
        w.view.setInt32(w.output+4,i,true);
        w.view.setUint8(w.output,1);
        core.cui_focus_id(w.ui,part(id,i));
      }
      return;
    }
  }
  if (index<0 || index>=n) return;
  const p = rows+size*index;
  const [first,...rest] = fields;
  const remove = rest.find(c => !c.label && c.role !== 'textbox');
  const [a,b] = rest.filter(c => c !== remove);
  if (gradient) {
    if (color(w,first,'Stop color',p+4)) w.view.setUint8(w.output,1);
    numberField(w,a,'Location',x(p)*100,0,100,'%');
    numberField(w,b,'Opacity',Math.round(w.view.getUint8(p+7)*100/255),0,100,'%');
  } else {
    w.select(first,'Interpolation');
    numberField(w,a,w.title(opts+40) || 'X',x(p),lower,upper);
    numberField(w,b,w.title(opts+44) || 'Y',x(p+4),x(opts+12),x(opts+16));
  }
  w.show(remove,{label:'Remove '+name,disabled:n<=2});
}

function timeline(w,tree,{core,part}) {
  const [,tracks,count,time,opts] = w.values;
  const x = p => w.view.getFloat32(p,true);
  const start = x(opts+4), end = x(opts+8), step = 1/x(opts+12);
  const loop = w.read(opts+24), finish = w.read(opts+28);
  const focusId = w.scope;
  const adjust = (p,label,min,max) => {
    const next = w.range(focusId,label,{label,value:Number(x(p).toPrecision(7)),min,max},step);
    if (next != null) w.view.setFloat32(p,next,true);
  };
  tree.enter({id:focusId,role:'group',label:w.name(),disabled:w.disabled});
  adjust(time,'Playhead',start,end);
  adjust(loop,'Loop start',start,x(finish));
  adjust(finish,'Loop end',x(loop),end);
  if (w.choose(focusId,'toggle',{label:'Toggle playback',focusId})) w.view.setUint8(w.output+3,1);

  let collapsed = Infinity;
  for (let i=0;i<count;i++) {
    const row = tracks+40*i;
    const depth = w.read(row+8);
    if (depth>collapsed) continue;
    const id = part(focusId,i), label = w.title(row);
    const group = i+1<count && w.read(row+48)>depth;
    const closed = group && !!w.view.getUint8(row+12);
    collapsed = closed ? depth : Infinity;
    const toggle = (offset,properties) => {
      if (w.choose(id,offset,{focusId,...properties})) {
        w.view.setUint8(row+offset,!w.view.getUint8(row+offset));
        w.view.setUint8(w.output,1);
      }
    };
    if (group) toggle(12,{label,expanded:!closed});
    toggle(13,{label:'Mute '+label,pressed:!!w.view.getUint8(row+13)});
    const disabled = !!w.view.getUint8(row+14);
    toggle(14,{label:'Lock '+label,pressed:disabled});
    if (closed) continue;
    const keys = w.read(row+16), n = w.read(row+20), selected = w.read(row+28);
    const clips = w.read(row+32), m = w.read(row+36);
    function pick(kind,index) {
      core.web_timeline_pick(tracks,count,i,kind,index,x(time),opts,w.output);
    }
    w.page(n+m,k => {
      const key = k<n;
      const p = key ? keys+k*28 : clips+(k-n)*20;
      const title = key ? label+' key '+(k+1) : w.title(p+12);
      const pressed = key ? !!selected && !!w.view.getUint8(selected+k) : !!w.view.getUint8(p+16);
      const description = Number(x(p).toPrecision(7))+' s'+(key ? '' : '–'+Number(x(p+4).toPrecision(7))+' s');
      if (w.choose(id,'part'+k,{label:title,pressed,description,disabled,focusId})) pick(key ? 0 : 1,key ? k : k-n);
    },{key:id,label});
    if (n<w.read(row+24) && w.choose(id,'new',{label:'Add key to '+label,disabled,focusId})) pick(2,0);
  }
  tree.leave();
}

// Expose the native editing targets and the timeline's frame-based commands.
export function keyframes(watch,tree,abi) {
  watch('curve_editor_ex gradient_editor_ex',w => points(w,tree,abi));
  watch('timeline_editor_ex',w => timeline(w,tree,abi),{layout:false});
  watch('flame_graph_ex',w => {
    const [,spans,count,,selected] = w.values;
    const current = w.view.getInt32(selected,true);
    w.page(count,i => {
      const p = spans+32*i;
      const a = w.view.getFloat64(p+8,true), b = w.view.getFloat64(p+16,true);
      if (w.choose(w.scope,i,{label:w.title(p),focusId:w.scope,pressed:i === current,
        description:a+'–'+b+' s'})) {
        w.view.setInt32(selected,i,true);
        w.view.setUint8(w.output,1);
      }
    },{id:w.scope});
  },{layout:false});
}
