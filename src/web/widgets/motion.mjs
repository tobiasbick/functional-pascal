// [Documentation](../../../docs/pascal/program-structure/compiler/web-widgets.md)

// Report complete phrases, independent of animation phase or reduced motion.
// A tour exposes its current card and the one target it allows the user to edit.
export function motion(watch,tree,{caption}) {
  watch('shimmer_text_ex gradient_text_ex typewriter_ex text_reveal_ex',w => {
    const index = w.kind === 'typewriter_ex' || w.kind === 'text_reveal_ex' ? 1 : 0;
    tree.add({text:caption(w.values[index])});
  },{layout:false});
  watch('word_rotate_ex',w => {
    const [,words,count] = w.values;
    w.page(count,i => tree.add({text:w.title(words+i*4)}));
  },{layout:false});
  watch('loader_ex',() => tree.add({role:'progressbar',label:'Loading'}),{layout:false});
  watch('spotlight_begin dock_begin',w => {
    tree.enter({role:w.kind === 'dock_begin' ? 'toolbar' : 'group',label:w.name(),key:w.scope});
  },{layout:false});
  watch('spotlight_end dock_end',() => tree.leave(),{layout:false});
  watch('dock_item_ex',w => {
    const [,key,opts] = w.values;
    const running = opts && w.view.getUint8(opts+8);
    const count = opts && w.view.getInt32(opts+12,true);
    const detail = [running && 'Running',count > 0 && count+' notifications'].filter(Boolean);
    w.show(w.controls[0],{label:w.name(key),description:detail.join(', ') || undefined});
  });
  watch('tour_ex',w => {
    const [,steps,count,position,opts] = w.values;
    const index = w.read(position);
    if (index >= count || w.result) return;
    const step = steps+index*16;
    const target = !(opts && w.view.getUint8(opts+12)) && w.read(step);
    const title = w.title(step+4) || w.name();
    tree.begin(title,target | 0);
    tree.add({role:'heading',level:2,label:title});
    tree.add({role:'status',text:(index+1)+' of '+count});
    tree.add({text:w.title(step+8)});
    for (const button of w.popups) {
      if (button.focusable && button.popup === (w.scope ^ 0xca2d))
        w.show(button,{label:button.label || 'End the tour'});
    }
    tree.end();
  });
}
