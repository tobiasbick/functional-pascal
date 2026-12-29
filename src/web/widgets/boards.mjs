// [Documentation](../../../docs/pascal/program-structure/compiler/web-widgets.md)

// Use CUI's real focus targets for the graph, cards and inline titles.
// Keep source selection local to a single board. No frame pointers survive.
export function boards(watch,tree,{core,caption}) {
  let board, card;
  let previous = new Map(), current = new Map();
  watch('node_editor_begin_ex board_begin_ex',w => {
    if (!w.result) return;
    const id = w.scope;
    const root = w.controls[0];
    const label = w.name();
    tree.enter({id:root?.id,key:id,role:'group',label,disabled:w.disabled});
    if (w.kind === 'board_begin_ex') {
      board = {id,source:previous.get(id),items:new Set()};
      if (w.choose(id,'create',{label:'Add card'})) core.web_board_create(w.ui);
    }
  });
  watch('node_begin_ex',w => {
    const [,x,y,title] = w.values;
    const selected = !!core.web_node_selected(w.ui);
    const point = [x,y].map(p => Math.round(w.view.getFloat32(p,true))).join(', ');
    tree.enter({id:w.controls[0]?.id,label:caption(title),role:'group',disabled:w.disabled,
      description:(selected ? 'Selected, ' : '')+point,keyshortcuts:'ArrowLeft ArrowRight ArrowUp ArrowDown'});
  });
  watch('node_input_ex node_output_ex',w => {
    const prefix = w.kind === 'node_input_ex' ? 'Input' : 'Output';
    tree.add({text:prefix+' '+caption(w.values[1])});
  },{layout:false});
  watch('node_link',w => {
    tree.add({text:'Link '+w.values[1]+' to '+w.values[2]});
  },{layout:false});
  watch('node_end node_editor_end',() => tree.leave(),{layout:false});

  watch('board_item_begin_ex',w => {
    if (!w.result || !board) return;
    const [id,p] = w.values;
    const selected = core.cui_board_selected(w.ui,id);
    const point = [p,p+4].map(q => Math.round(w.view.getFloat32(q,true))).join(', ');
    card = {id,label:'Card '+id};
    board.items.add(id);
    tree.enter({id:w.controls[0]?.id,role:'group',label:card.label,disabled:w.disabled,
      description:(selected ? 'Selected, ' : '')+point,
      keyshortcuts:'ArrowLeft ArrowRight ArrowUp ArrowDown Delete'});
    const source = board.source;
    const action = source === id ? 'Cancel connection' :
      (source === undefined ? 'Connect from card ' : 'Connect to card ')+id;
    if (w.choose(board.id,'join'+id,{label:action})) {
      if (source !== undefined && source !== id) board.join = [source,id];
      board.source = source === undefined ? id : undefined;
    }
    if (w.choose(board.id,'delete'+id,{label:'Delete card '+id})) core.web_board_delete(w.ui,id,0);
  });
  function inline(w,label) {
    const control = w.controls[0];
    if (control?.role === 'textbox') w.show(control,{label});
    else if (control) w.show(control,{label:'Edit '+label,text:control.label,description:control.label});
  }
  watch('inline_edit_ex',w => {
    inline(w,card ? 'title of card '+card.id : w.name());
  });
  watch('board_item_end',() => {
    if (card) tree.leave();
    card = undefined;
  },{layout:false});
  watch('board_link_ex',w => {
    const [id,from,to] = w.values;
    const label = 'link '+from+' to '+to;
    inline(w,label);
    if (w.choose(board.id,'remove'+id,{label:'Remove '+label})) core.web_board_delete(w.ui,id,1);
  });
  watch('board_link_created',w => {
    if (!board?.join) return;
    core.web_board_connect(w.ui,...board.join);
    board.join = undefined;
    if (!w.result) return core.cui_board_link_created(w.ui,...w.values);
  },{layout:false});
  watch('board_end',() => {
    if (board.items.has(board.source)) current.set(board.id,board.source);
    board = undefined;
    tree.leave();
  },{layout:false});
  return () => { previous = current; current = new Map(); };
}
