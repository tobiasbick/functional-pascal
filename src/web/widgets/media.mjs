// [Documentation](../../../docs/pascal/program-structure/compiler/web-widgets.md)

// Bind each voice and transport button to its own scoped CUI ID. Only the
// painted Now Playing scrubber needs a separate keyboard action.
export function media(watch,tree) {
  watch('voice_wave_ex',w => {
    const [key,,,opts] = w.values;
    const value = opts && w.read(opts+8);
    if (!value) tree.add({role:'img',label:w.name(key)});
    else w.show(w.controls[0],{role:'slider',label:w.name(key),action:false,min:0,max:1,
      value:w.view.getFloat32(value,true)});
  });

  watch('voice_note_ex',w => {
    const [key,note] = w.values;
    if (!note) return;
    tree.enter({role:'group',key:w.last,label:w.name(key)});
    const playing = !!w.view.getUint8(note+20);
    const duration = w.view.getFloat32(note+12,true);
    const position = w.view.getFloat32(note+8,true);
    for (const item of w.controls) {
      if (item.id === (w.last^0x9a1b)) w.show(item,{label:playing ? 'Pause' : 'Play'});
      else if (item.id === (w.last^0x5bee)) w.show(item,{label:'Playback speed',
        description:w.view.getFloat32(note+16,true)+'×'});
      else w.show(item,{role:'slider',action:false,label:'Position',min:0,max:duration,value:position});
    }
    tree.leave();
  });

  watch('voice_session_ex',w => {
    const [key,state,,,opts] = w.values;
    tree.enter({role:'group',label:w.name(key,opts && w.title(opts+8)),key:w.last});
    tree.add({role:'status',text:['Idle','Listening','Thinking','Speaking','Muted'][state]});
    for (const item of w.controls) w.show(item);
    tree.leave();
  });

  watch('now_playing_ex',w => {
    const [key,track] = w.values;
    if (!track) return;
    const title = w.name(key,w.title(track));
    const duration = w.view.getFloat32(track+20,true);
    const playing = !!w.view.getUint8(track+24);
    tree.enter({role:'group',key:w.last,label:title,description:w.title(track+4)});
    let next;
    if (duration > 0) next = w.range(w.last,0,{label:'Seek '+title,min:0,max:duration,
      value:w.view.getFloat32(track+16,true)},1);
    let after = false;
    for (const item of w.controls) {
      if (item.id === (w.last^0x91a7)) {
        w.show(item,{label:playing ? 'Pause' : 'Play'});
        after = true;
      } else w.show(item,{label:after ? 'Next' : 'Previous'});
    }
    tree.leave();
    if (next !== undefined) {
      w.view.setFloat32(track+16,next,true);
      return w.result | 8;
    }
  });
}
