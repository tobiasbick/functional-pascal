// [Documentation](../../../docs/pascal/program-structure/compiler/web-widgets.md)

// Offer the two sides of a swipe and the adjacent positions of a reorder
// list as explicit actions. CUI and FPAS still own the item order and events.
export function gestures(watch,tree,{core}) {
  const swipes = [], lists = [];
  let move;
  watch('swipe_item_begin',w => {
    const [,left,l,right,r] = w.values;
    const id = w.scope;
    tree.enter({role:'group',label:w.name(),key:id});
    let action;
    for (const [items,count,offset] of [[left,l,0],[right,r,100]]) {
      for (let i=0;i<count;i++) {
        const label = w.title(items+12*i+4);
        if (w.choose(id,i+offset,{label})) action = i+offset;
      }
    }
    swipes.push(action);
  },{layout:false});
  watch('swipe_item_end',w => {
    tree.leave();
    const action = swipes.pop();
    if (w.result < 0) return action;
  },{layout:false});
  watch('reorder_begin',w => {
    const [,order,count] = w.values;
    const id = w.scope, label = w.name();
    if (move?.id === id) {
      core.web_reorder(w.ui,id,move.from,move.to,move.item,move.neighbor);
      move = undefined;
    }
    // Snapshot indices only. A later frame can supply different backing memory.
    const items = Array.from({length:count},(_,i) => w.read(order+4*i));
    lists.push({id,items,label});
    tree.enter({role:'list',key:id,label,disabled:w.disabled});
  },{layout:false});
  watch('reorder_item_begin',w => {
    const list = lists.at(-1), i = w.values[0];
    const row = {role:'listitem',key:'item'+list.items[i],posinset:i+1,setsize:list.items.length};
    list.row = row;
    tree.enter(row);
  },{layout:false});
  watch('reorder_item_end',w => {
    const {id,items,label,row} = lists.at(-1);
    const from = row.posinset-1;
    const caption = row.children.find(c => !c.role);
    const name = caption?.text || caption?.label || label+' '+row.posinset;
    for (const to of [from-1,from+1]) {
      const disabled = w.disabled || to < 0 || to >= items.length;
      const action = {id,from,to,item:items[from],neighbor:items[to]};
      const direction = to < from ? 'up' : 'down';
      tree.add({role:'button',key:direction,disabled,label:'Move '+name+' '+direction,
        choose:() => { move = action; }});
    }
    tree.leave();
  },{layout:false});
  watch('reorder_end',() => {
    lists.pop();
    tree.leave();
  },{layout:false});
  watch('signature_pad_ex',w => {
    const label = w.name();
    const count = core.web_strokes(w.ui,w.values[0]);
    const down = !!(w.result&2);
    const position = 'X '+((w.result>>8)&255)+'%, Y '+((w.result>>16)&255)+'%';
    tree.enter({role:'group',key:w.scope,label,description:count === 1 ? '1 stroke' : count+' strokes'});
    tree.add({role:'button',id:w.scope,action:true,label:'Pen '+label,pressed:down,disabled:w.disabled,
      keyshortcuts:'ArrowLeft ArrowRight ArrowUp ArrowDown Space Enter Escape',
      description:position+'. Arrows move, Shift moves faster, Space toggles ink.',
      focusDescription:(down ? 'Pen down. ' : 'Pen up. ')+position});
    if (count) w.show(w.controls[0],{label:'Clear '+label});
    tree.leave();
    return w.result&1;
  },{submit:core.web_signature_pad});
  return () => { move = undefined; };
}
