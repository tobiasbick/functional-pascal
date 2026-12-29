// [Documentation](../../../docs/pascal/program-structure/compiler/web-widgets.md)

// Report only the JSON rows CUI actually built. Keep its original node IDs
// for selection, including repeated keys, escaped text and collapsed arrays.
export function documents(watch,tree,{core,caption}) {
  watch('code_block_ex',w => {
    const [key,source,opts] = w.values;
    const label = w.name(key,opts && w.title(opts+8));
    const lines = caption(source).split(/\r?\n/);
    tree.enter({role:'group',label,key:w.scope,description:opts ? w.title(opts+4) || undefined : undefined});
    w.show(w.controls[0],{label:'Copy '+label});
    w.page(lines.length,i => {
      tree.add({role:'code',key:i+1,text:lines[i]});
    },{label:'Source lines'});
    tree.leave();
  });
  watch('json_view_ex',w => {
    const label = w.name(), id = w.scope;
    if (!w.result) {
      tree.add({role:'alert',key:id,text:label+' — Invalid JSON'});
      return;
    }
    const selected = core.web_json_selected(w.ui,id);
    const rows = w.nodes.filter(c => c.id);
    tree.enter({role:'tree',key:id,label});
    w.page(rows.length,i => {
      const row = rows[i];
      const flags = core.web_json_row(w.ui,row.index,row.id);
      if (!flags) return;
      w.command(row,{role:'treeitem',level:flags>>2,selected:row.id === selected,
        expanded:flags&1 ? !!(flags&2) : undefined,text:row.label});
    },{label:'JSON values'});
    tree.leave();
  });
  watch('toc',w => {
    const [,items] = w.values;
    tree.enter({role:'navigation',label:w.name(),key:w.scope});
    for (const [i,row] of w.controls.entries()) {
      w.show(row,{role:'link',label:w.title(items+12*i),current:i === w.result ? 'location' : undefined});
    }
    tree.leave();
  });
  watch('split_begin',w => {
    const [,value,opts] = w.values;
    const min = core.web_split_limit(w.ui,opts,0);
    const max = Math.max(min,core.web_split_limit(w.ui,opts,1));
    const ratio = Math.min(max,Math.max(min,w.view.getFloat32(value,true)));
    const next = w.range(w.scope,0,{role:'separator',label:w.name(),min,max,value:ratio,
      orientation:opts && w.view.getUint8(opts+4) ? 'horizontal' : 'vertical',
      valuetext:Math.round(ratio*100)+'%',disabled:max <= min},0.01);
    if (next !== undefined) w.view.setFloat32(value,next,true);
  },{layout:false});
}
