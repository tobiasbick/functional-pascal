// [Documentation](../../../docs/pascal/program-structure/compiler/web-widgets.md)

// Report positions in source pixels. CUI owns panning, zoom and keyboard
// movement. Expose equivalent resize operations for the painted crop handles.
export function pictures(watch,tree) {
  watch('image_viewer_ex',w => {
    const [, ,width,height,p] = w.values;
    const zoom = w.view.getFloat32(p,true);
    const description = width+' × '+height+', '+(zoom ? Math.round(100*zoom)+'%' : 'Fit');
    w.show(w.controls[0],{role:'group',label:w.name(),description,action:false,
      keyshortcuts:'ArrowLeft ArrowRight ArrowUp ArrowDown = - 0 1'});
    const labels = ['Zoom out','Zoom in','Fit image'];
    for (const [i,label] of labels.entries()) w.show(w.controls[i+1],{label});
  });

  watch('image_compare_ex',w => {
    const [, , ,p,opts] = w.values;
    const value = w.view.getFloat32(p,true);
    const before = opts && w.title(opts+16) || 'Before';
    const after = opts && w.title(opts+20) || 'After';
    const percent = Math.round(100*value);
    w.show(w.controls[0],{role:'slider',label:w.name(),min:0,max:1,value,action:false,
      valuetext:percent+'% '+before+', '+(100-percent)+'% '+after});
  });

  watch('cropper_ex',w => {
    const [, ,width,height,p,opts] = w.values;
    const label = w.name();
    const id = w.controls[0]?.id;
    const crop = new Float32Array(w.view.buffer,p,4);
    const [x,y,a,b] = crop;
    const aspect = opts && (w.view.getUint8(opts+24) ? 1 : w.view.getFloat32(opts+20,true));
    const minimum = opts && w.view.getFloat32(opts+28,true) || 16;
    const min = Math.min(minimum,width,height);
    tree.enter({role:'group',label,id,disabled:w.disabled,keyshortcuts:'ArrowLeft ArrowRight ArrowUp ArrowDown'});
    const move = (axis,name,max) => w.range(w.scope,axis,{label:name,min:0,max,value:crop[axis]},1);
    const resize = (axis,name,max,ratio) => {
      const bound = Math.min(max,ratio ? (axis === 2 ? height-y : width-x)*ratio : max);
      const least = Math.max(min,ratio ? min*ratio : min);
      return w.range(w.scope,axis,{label:name,min:Math.min(bound,least),max:bound,
        value:crop[axis],disabled:bound < least},1);
    };
    const left = move(0,'Crop left',width-a);
    const top = move(1,'Crop top',height-b);
    const wide = resize(2,'Crop width',width-x,aspect);
    const tall = resize(3,'Crop height',height-y,aspect ? 1/aspect : 0);
    if (left !== undefined) crop[0] = left;
    if (top !== undefined) crop[1] = top;
    if (wide !== undefined) {
      crop[2] = wide;
      if (aspect) crop[3] = wide/aspect;
    }
    if (tall !== undefined) {
      crop[3] = tall;
      if (aspect) crop[2] = tall*aspect;
    }
    tree.leave();
  });
  // Apply start and end points on consecutive model submissions. All state
  // is per session and scoped control. The view owns the gesture lifetime.
  let previous = new Map(), current = new Map();
  watch('web_image_input',w => {
    const [,area,active,point] = w.values;
    const id = w.scope;
    const state = previous.get(id) || {points:[25,25,75,75]};
    const release = state.dragging && active;
    state.dragging = false;
    current.set(id,state);
    tree.enter({role:'group',label:w.name(),key:id,disabled:w.disabled});
    const names = ['Start X','Start Y','End X','End Y'];
    for (const [i,label] of names.entries()) {
      const value = state.points[i];
      const next = w.range(id,i,{label,min:0,max:100,value,valuetext:value+'%'},1);
      if (next !== undefined) state.points[i] = next;
    }
    const drag = w.choose(id,'drag',{label:area ? 'Select area' : 'Pan image',disabled:!!active});
    const up = w.choose(id,'up',{label:'Scroll up',disabled:!!active});
    const down = w.choose(id,'down',{label:'Scroll down',disabled:!!active});
    tree.leave();
    if (w.disabled || (!release && !drag && !up && !down)) return;
    state.dragging = drag;
    const offset = release ? 2 : 0;
    w.view.setFloat32(point,state.points[offset]/100,true);
    w.view.setFloat32(point+4,state.points[offset+1]/100,true);
    return release ? 2 : drag ? 1 : up ? 3 : 4;
  },{layout:false});
  return () => { previous = current; current = new Map(); };
}
