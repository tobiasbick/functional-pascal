// [Documentation](../../../docs/pascal/program-structure/compiler/web-widgets.md)

// Sliders use the keyboard target of the actual track, not a tool button in
// the same well. Values and ticks come from CUI's in/out arguments.
export function studio(watch,tree) {
  watch('knob_ex fader_ex gradient_slider_ex step_slider_ex ratio_slider_ex',w => {
    const [key,p,low,high,opts] = w.values;
    const knob = w.kind === 'knob_ex', fader = w.kind === 'fader_ex';
    const ratio = w.kind === 'ratio_slider_ex', steps = w.kind === 'step_slider_ex';
    const track = w.controls.find(x => x.id === w.last);
    const label = w.name(key,(knob || fader) && opts ? w.title(opts+4) : '');
    const unit = (knob || fader) && opts ? w.title(opts+12) : '';
    const value = steps ? w.view.getInt32(p,true) : w.view.getFloat32(ratio ? low : p,true);
    const slider = {label,role:'slider',action:false,min:ratio ? 0 : low,max:ratio ? 1 : high,value};
    if (unit) slider.valuetext = value + ' ' + unit;
    if (fader) slider.orientation = opts && w.view.getUint8(opts+20) ? 'horizontal' : 'vertical';
    if (ratio) slider.valuetext = Math.round(100*value) + '% ' + label + ', ' +
      Math.round(100*(1-value)) + '% ' + w.name(p);
    w.show(track,slider);
    if (!knob && !fader && !ratio && opts) {
      const tool = w.controls.find(x => x !== track);
      if (tool) w.show(tool,{label:w.title(opts+(steps ? 20 : 44)) || label+' action',
        pressed:!!w.view.getUint8(opts+(steps ? 24 : 48))});
    }
  });

  watch('level_meter_ex',w => {
    const [key,levels,count,opts] = w.values;
    const min = opts && w.view.getFloat32(opts+4,true) || -60;
    const max = opts && w.view.getFloat32(opts+8,true) || 0;
    for (let i=0;i<count;i++) {
      const peak = w.view.getFloat32(levels+i*4,true);
      const db = 20*Math.log10(peak);
      tree.add({role:'meter',label:w.name(key)+' '+(i+1),min,max,value:Math.max(min,Math.min(max,db)),
        valuetext:peak ? db.toFixed(1)+' dBFS' : 'Silent'});
    }
  },{layout:false});

  watch('aspect_picker_ex option_action_ex tab_bar_ex',w => {
    const [key,items,count,selection,,opts] = w.values;
    const tabs = w.kind === 'tab_bar_ex', aspects = w.kind === 'aspect_picker_ex';
    const label = w.name(key), n = aspects ? w.controls.length : count;
    const selected = w.view.getInt32(aspects ? items : selection,true);
    tree.enter({role:tabs ? 'tablist' : 'radiogroup',label,key:w.last});
    for (let i=0;i<n;i++) {
      const item = w.controls[i];
      if (!item) continue;
      const title = aspects ? item.label : tabs ? w.title(items+12*i+4) : w.title(items+4*i);
      w.show(item,tabs ? {role:'tab',label:title,selected:i===selected} :
        {role:'radio',label:title || label+' '+(i+1),checked:i===selected});
    }
    tree.leave();
    if (!aspects && !tabs && opts) w.show(w.controls[n],{
      label:w.title(opts+4) || label+' action',pressed:!!w.view.getUint8(opts+8)});
  });

  watch('palette_strip_ex',w => {
    const [key,colors,locks,count] = w.values;
    tree.enter({role:'group',label:w.name(key),key:w.last});
    for (let i=0;i<count;i++) {
      const rgb = [0,1,2].map(j => w.view.getUint8(colors+i*4+j).toString(16).padStart(2,'0')).join('');
      w.show(w.controls[i],{label:'Lock color '+(i+1)+' #'+rgb,pressed:!!w.view.getUint8(locks+i)});
    }
    w.show(w.controls[count],{label:'Shuffle'});
    tree.leave();
  });

  watch('seed_field_ex',w => {
    const [key,seed,lock] = w.values;
    tree.enter({role:'group',label:w.name(key),key:w.last});
    tree.add({text:String(w.read(seed))});
    w.show(w.controls[0],{label:'New seed'});
    if (lock) w.show(w.controls[1],{label:'Lock seed',pressed:!!w.view.getUint8(lock)});
    tree.leave();
  });

  watch('status_tag_ex',w => {
    const label = w.name();
    tree.add({role:'status',text:label});
    w.show(w.controls[0],{label:'Remove '+label});
  });

  watch('control_tile_ex',w => {
    const [key,on,opts] = w.values;
    const properties = {label:w.name(key),description:opts && w.title(opts+8) || undefined};
    if (on) Object.assign(properties,{role:'switch',checked:!!w.view.getUint8(on)});
    w.show(w.controls[0],properties);
  });
  watch('waveform_ex',w => {
    const progress = w.values[3];
    if (progress) w.show(w.controls[0],{role:'slider',action:false,label:w.name(),min:0,max:1,
      value:w.view.getFloat32(progress,true)});
    else tree.add({role:'img',label:w.name()});
  });
}
