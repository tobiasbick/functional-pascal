// [Documentation](../../../docs/pascal/program-structure/compiler/web-widgets.md)

const states = ['Pending','Running','Done','Failed','Skipped'];

// Expose public status, titles and available actions. Keep drafts, tool
// payloads, clipboard data and the contents of source URLs out of this tree.
export function conversation(watch,tree,{core,caption}) {
  watch('reasoning_begin',w => {
    const [key,opts] = w.values;
    const label = w.name(key,opts && w.title(opts+12) || w.controls[0]?.label || 'Reasoning');
    w.show(w.controls[0],{label,expanded:!!w.result});
  });
  watch('tool_call_ex',w => {
    const [key,name,opts] = w.values;
    const label = w.name(key,caption(name));
    const description = states[opts ? w.read(opts+4) : 0];
    if (w.controls.length) w.show(w.controls[0],{label,description,expanded:!!core.web_tool_open(w.ui,w.last)});
    else tree.add({role:'status',text:label,description});
  });
  watch('agent_status_ex',w => {
    const [text,opts] = w.values;
    tree.add({role:'status',text:caption(text),description:states[opts ? w.read(opts+4) : 0]});
  },{layout:false});
  watch('agent_plan_ex',w => {
    const [key,steps,count,opts] = w.values;
    const label = w.name(key,opts && w.title(opts+4) || 'Plan');
    let result = w.result;
    tree.enter({role:'list',key:w.last,label});
    for (let i=0;i<count;i++) {
      const row = steps+i*12;
      const description = [states[w.read(row+8)],w.title(row+4)].filter(Boolean).join(', ');
      tree.enter({role:'listitem'});
      if (w.choose(w.last,i,{label:w.title(row),description})) result = i;
      tree.leave();
    }
    tree.leave();
    return result;
  },{layout:false});
  watch('context_meter_ex',w => {
    const [key,used,limit,opts] = w.values;
    const unit = opts && w.title(opts+12);
    if (limit > 0) tree.add({role:'meter',label:w.name(key),min:0,max:limit,value:Math.min(used,limit),
      valuetext:[used,'of',limit,unit].filter(x => x !== '').join(' ')});
  },{layout:false});

  watch('source_list prompt_suggestions_ex',w => {
    const [key,items,count] = w.values;
    const prompt = w.kind === 'prompt_suggestions_ex';
    tree.enter({role:'group',label:w.name(key),key:w.last});
    for (let i=0;i<count;i++) {
      const base = items+12*i;
      w.show(w.controls[i],{label:w.title(base+(prompt ? 4 : 0)) || 'Source '+(i+1),
        description:prompt && w.title(base+8) || undefined});
    }
    tree.leave();
  });
  watch('citation',w => {
    const [index,source] = w.values;
    w.show(w.controls[0],{label:'Citation '+index,description:source && w.title(source) || undefined});
  });
  watch('response_actions_ex',w => {
    const [key,opts] = w.values;
    const vote = opts && w.read(opts+8);
    const current = vote && w.view.getInt32(vote,true);
    const names = [];
    if (opts && w.read(opts+4)) names.push('Copy');
    if (!opts || !w.view.getUint8(opts+12)) names.push('Regenerate');
    names.push('Good response','Bad response');
    if (!opts || !w.view.getUint8(opts+13)) names.push('Share');
    tree.enter({role:'group',key:w.last,label:w.name(key)});
    for (const [i,label] of names.entries()) {
      const pressed = label === 'Good response' ? current > 0 : label === 'Bad response' ? current < 0 : undefined;
      w.show(w.controls[i],{label,pressed});
    }
    tree.leave();
  });

  watch('chat_composer_ex',w => {
    const [key,,,opts] = w.values;
    const id = core.cui_make_id(w.ui,key);
    const busy = opts && w.view.getUint8(opts+8);
    const attachments = opts && w.read(opts+12), count = opts && w.read(opts+16);
    const recording = opts && w.view.getUint8(opts+49);
    tree.enter({role:'group',key:id,label:w.name(key)});
    let attachment = 0, attach = false;
    for (const item of w.controls) {
      if (item.id === (id^0xf1e1d)) {
        w.show(item,{role:'textbox',action:false,multiline:true,label:w.name(key,item.label || 'Message')});
      } else if (item.id === (id^0x5e7d)) {
        w.show(item,{label:recording ? 'Send recording' : busy ? 'Stop' : 'Send',
          disabled:item.disabled || !core.web_composer_ready(w.ui,id)});
      } else if (item.id === (id^0x41c0)) w.show(item,{label:'Record a voice message'});
      else if (item.id === (id^0xca9c)) w.show(item,{label:'Cancel recording'});
      else if (attachment < count) w.show(item,{label:'Remove '+w.title(attachments+4*attachment++)});
      else if (!attach) {
        w.show(item,{label:'Attach files'});
        attach = true;
      } else w.show(item,{label:item.label || 'Model',haspopup:'listbox'});
    }
    tree.leave();
  });
}
