// [Documentation](../../../docs/pascal/program-structure/compiler/web-widgets.md)

// Balance nested child views with their CUI begin/end calls. Only the active
// slide or top card belongs in the reading order.
export function slides(watch,tree) {
  const stack = [];
  watch('carousel_begin card_stack_begin',w => {
    const carousel = w.kind === 'carousel_begin';
    if (carousel && !w.result) return;
    const [,count,position,opts] = w.values;
    const current = carousel ? w.read(position) : 0;
    const id = w.scope ^ (carousel ? 0x71e3 : 0x70b);
    const label = w.name();
    tree.enter({id,key:w.scope,role:'group',label,disabled:w.disabled || !count,
      description:count ? (current+1)+' of '+count : 'Empty',
      keyshortcuts:'ArrowLeft ArrowRight'});
    stack.push({carousel,current,index:0});
    if (carousel && count > 1 && !(opts && w.view.getUint8(opts+17))) {
      for (let i=0;i<Math.min(64,count);i++) {
        if (w.choose(id,i,{label:'Slide '+(i+1),pressed:i === current,focusId:id}))
          w.view.setInt32(position,i,true);
      }
    }
  },{layout:false});
  watch('carousel_slide_begin card_stack_item_begin',w => {
    const top = stack.at(-1);
    const index = top.carousel ? top.index++ : w.values[0];
    tree.enter({role:'group',label:(top.carousel ? 'Slide ' : 'Card ')+(index+1),
      key:'item'+index,hidden:index !== top.current});
  },{layout:false});
  watch('carousel_slide_end card_stack_item_end',() => tree.leave(),{layout:false});
  watch('carousel_end card_stack_end',w => {
    const top = stack.pop();
    if (top.carousel) {
      w.show(w.controls[0],{label:'Previous slide'});
      w.show(w.controls[1],{label:'Next slide'});
    }
    tree.leave();
  });
}
