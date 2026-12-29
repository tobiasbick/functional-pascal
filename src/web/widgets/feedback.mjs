// [Documentation](../../../docs/pascal/program-structure/compiler/web-widgets.md)

// Compact pagination can omit intermediate pages. Use only submitted
// controls, preserving the endpoints and disabled state after a resize.
export function feedback(watch,tree,{caption}) {
  watch('pagination',w => {
    const [,page,count] = w.values;
    const value = w.read(page);
    tree.enter({role:'navigation',label:w.name(),key:w.scope,description:(value+1)+' of '+count});
    w.show(w.controls[0],{label:'Previous page',disabled:value === 0});
    for (const c of w.controls.slice(1,-1)) {
      w.show(c,{label:'Page '+c.label,current:Number(c.label) === value+1 ? 'page' : undefined});
    }
    w.show(w.controls.at(-1),{label:'Next page',disabled:value+1 === count});
    tree.leave();
  });
  watch('stepper',w => {
    const [names,count,current] = w.values;
    tree.enter({role:'list',label:'Steps'});
    for (let i=0;i<count;i++) {
      tree.add({role:'listitem',text:w.title(names+i*4),current:i === current ? 'step' : undefined,
        description:i < current ? 'Complete' : undefined});
    }
    tree.leave();
  },{layout:false});
  watch('status_spinner_ex',w => {
    const status = w.values[1];
    if (status) tree.add({role:'status',label:w.name(),key:w.scope,
      text:['','Busy','Success','Failed'][status],busy:status === 1});
  },{layout:false});
  watch('spinner_ex',() => {
    tree.add({role:'progressbar',label:'Loading',busy:true});
  },{layout:false});
  watch('timeline_item_ex',w => {
    tree.add({text:w.nodes.map(c => c.text).filter(Boolean).join(', ')});
  });
  watch('avatar_ex',w => {
    const [name,opts] = w.values;
    tree.add({role:'img',label:caption(name),description:opts ? w.title(opts+12) || undefined : undefined});
  },{layout:false});
  watch('avatar_group',w => {
    const [names,count,limit] = w.values;
    const visible = limit > 0 ? Math.min(count,limit) : count;
    tree.enter({role:'group',label:'Participants'});
    for (let i=0;i<visible;i++) tree.add({role:'img',label:w.title(names+4*i)});
    if (visible<count) tree.add({text:(count-visible)+' more'});
    tree.leave();
  },{layout:false});
  watch('empty_state_ex',w => {
    const [title,opts] = w.values;
    tree.enter({role:'group',label:caption(title),key:w.scope});
    if (opts && w.read(opts+8)) tree.add({text:w.title(opts+8)});
    w.show(w.controls[0]);
    tree.leave();
  });
  watch('toast_ex',w => {
    const [title,opts] = w.values;
    tree.add({role:'status',text:caption(title),description:opts ? w.title(opts+4) || undefined : undefined});
  },{layout:false});
}
