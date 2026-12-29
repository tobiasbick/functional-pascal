// [Documentation](../../../docs/pascal/program-structure/compiler/web-widgets.md)

// List the same direct children as the native CUI view. Selection,
// activation, filtering and the edit field all use the real browser state.
export function storage(watch,tree,{core,caption},browse) {
  watch('file_browser_ex file_picker_ex',w => {
    const modal = w.kind === 'file_picker_ex';
    const items = modal ? w.popups : w.nodes;
    const list = core.web_file_list_id();
    const at = items.findIndex(x => x.id === list);
    if (at < 0) return;
    if (modal) tree.begin(items.find(x => x.text)?.text || w.name());
    const toolbar = items.slice(0,at).filter(x => x.focusable);
    if (modal) w.show(toolbar.shift(),{label:'Close dialog'});
    const labels = ['Back','Forward','Parent folder'];
    for (const [i,control] of toolbar.entries()) {
      w.show(control,{label:labels[i] || control.label || 'Refresh files'});
    }
    const folderPicker = browse && 'webkitdirectory' in HTMLInputElement.prototype;
    if (browse) tree.add({role:'button',key:'browse'+list,label:'Choose local files',
      disabled:w.disabled,keyshortcuts:'F4',immediate:true,choose:() => browse(false)});
    if (folderPicker) tree.add({role:'button',key:'folder'+list,label:'Choose local folder',
      disabled:w.disabled,keyshortcuts:'Shift+F4',immediate:true,choose:() => browse(true)});

    const selected = core.web_file_selection(w.ui);
    const order = core.web_file_sort(w.ui);
    const rows = [];
    for (const child of items.slice(at+1)) {
      if (!child.id || child.focusable) continue;
      const column = ((child.id ^ list ^ 0x115d) >>> 0) - 0x4ead0;
      if (column >= 0 && column < 3) {
        const description = Math.abs(order) === column + 1 ?
          (order > 0 ? 'Ascending' : 'Descending') : undefined;
        w.command(child,{label:'Sort by '+child.label,description});
      } else {
        const name = caption(core.web_file_name(w.ui,child.id));
        if (name) rows.push({child,name});
      }
    }

    const owner = items[at];
    if (owner.label) tree.add({role:'status',text:owner.label});
    tree.enter({id:list,role:'listbox',label:w.name(),disabled:owner.disabled || w.disabled,
      navigate(key,shift) {
        if (key !== 'F4' || !browse || (shift && !folderPicker)) return false;
        browse(shift);
        return true;
      }});
    for (const {child,name} of rows) {
      const active = child.id === selected;
      const description = core.web_file_directory(w.ui,child.id) ? 'Folder' : child.label.slice(name.length).trim();
      w.command(child,{role:'option',label:name,description,
        text:name,selected:active,active});
    }
    tree.leave();
    const current = rows.find(row => row.child.id === selected);
    if (!modal && current) w.command(current.child,{label:'Open '+current.name},2);
    if (modal) {
      for (const control of items.slice(at+1).filter(x => x.focusable))
        w.show(control,{label:control.role === 'textbox' ? 'File name' : control.label});
      tree.end();
    }
  });

  watch('terminal_ex',w => {
    const buffer = w.values[1];
    const count = w.read(buffer+20);
    const lines = [];
    for (let i=Math.max(0,count-64);i<count;i++)
      lines.push(caption(core.web_terminal_line(w.ui,buffer,i)));
    tree.add({role:'log',key:w.scope,label:w.name(),text:lines.join('\n')});
    w.show(w.controls[0],{label:w.name()+' command',description:w.nodes.find(x => x.text)?.text});
  });
}
