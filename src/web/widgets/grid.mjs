// [Documentation](../../../docs/pascal/program-structure/compiler/web-widgets.md)

import {gridNavigation} from './grid-navigation.mjs';

// DOM actions identify the submitted row, column and model entry. Recheck each
// action against the next frame before using any CUI pointer from that frame.
export function gridControls(imports,tree,{core,caption,label},request,current) {
  const navigation = gridNavigation(request,core);
  let pending, retry, previous = new Map(), active = new Map();
  function target(t,kind,name) {
    return JSON.stringify([t.id,t.row.key,t.cells,kind,name]);
  }
  function choose(key) {
    return () => { pending = {key}; };
  }
  function consume(key) {
    if (pending?.key !== key) return false;
    pending = undefined;
    return true;
  }

  imports.cui_web_grid_edit = (ui,buf,cap,path,value) => {
    const t = current(), cell = t.cell;
    const committed = caption(value);
    const key = target(t,'edit',[caption(path),cap,committed]);
    const disabled = t.disabled || !!core.cui_is_disabled(ui);
    const before = core.web_grid_editor(ui);
    if (before && previous.get(t.id) !== key) core.web_grid_cancel(ui);
    const open = !cell.hidden && !disabled && pending?.key === key && !core.cui__keys_covered(ui);
    const submit = open ? core.web_grid_open : core.cui_web_grid_edit;
    const result = submit(ui,buf,cap,path,value);
    const id = core.web_grid_editor(ui);
    if (open) {
      // The old editor can follow this one in row order. Give it one frame
      // to commit on focus loss before starting the requested editor.
      if (!id && previous.has(t.id) && !pending.retried) retry = {key,retried:true};
      pending = undefined;
    }
    if (before !== id) request();
    if (cell.hidden) return result;
    cell.readonly = disabled;
    const column = t.titles[t.cells-1] || 'Column ' + t.cells;
    const name = column + ', row ' + (t.row.rowindex-1);
    if (id) {
      t.editor = id;
      active.set(t.id,key);
      cell.editor = {role:'textbox',id,label:name,disabled};
    } else {
      // The reader can cache a cell before the keyboard cursor reaches it.
      // Expose its committed value while the cell is visible and closed.
      cell.label = ['Edit ' + name,committed].filter(Boolean).join(', ');
      cell.editor = {role:'button',key,focusId:t.id,label:'Edit ' + name,
        text:committed,description:committed,disabled,choose:choose(key)};
    }
    tree.add(cell.editor);
    return result;
  };

  imports.cui_tree_cell = (ui,key,depth,branch,open,icon) => {
    const t = current();
    let result = core.cui_tree_cell(ui,key,depth,branch,open,icon);
    const text = caption(key).split('###')[0];
    if (!t) {
      tree.add({text});
      return result;
    }
    if (t.cell.hidden) return result;
    t.table.role = 'treegrid';
    t.row.level = depth+1;
    if (branch && open) {
      const disabled = t.disabled || !!core.cui_is_disabled(ui);
      const token = target(t,'branch',text);
      const view = new DataView(core.memory.buffer);
      if (!disabled && !core.cui__keys_covered(ui) && consume(token) && !result) {
        view.setUint8(open,view.getUint8(open) ? 0 : 1);
        result = 1;
      }
      const expanded = !!view.getUint8(open);
      t.row.expanded = expanded;
      t.cell.disclosure = {role:'button',key:token,focusId:t.id,label:text,expanded,disabled,choose:choose(token)};
      tree.add(t.cell.disclosure);
    } else tree.add({text});
    return result;
  };

  imports.cui_filter_bar = (ui,key,fields,count,masks,search,cap) => {
    const id = core.cui_make_id(ui,key);
    let result = core.cui_filter_bar(ui,key,fields,count,masks,search,cap);
    const disabled = !!core.cui_is_disabled(ui);
    const title = label('filter',key,id);
    tree.enter({role:'group',key:id,label:title});
    if (search) tree.add({role:'searchbox',id:core.web_filter_search(ui,key),
      label:label('filter-search',key,id,'Search ' + title),disabled});
    const view = new DataView(core.memory.buffer);
    for (let i=0;i<count;i++) {
      const field = fields+i*16;
      const name = caption(view.getUint32(field,true));
      const values = view.getUint32(field+8,true);
      const n = view.getInt32(field+12,true);
      tree.enter({role:'group',label:name});
      for (let j=0;j<n;j++) {
        const text = caption(view.getUint32(values+4*j,true));
        const token = JSON.stringify([id,'filter',i,j,name,text]);
        const ptr = masks+4*i, bit = 1 << j;
        if (!disabled && !core.cui__keys_covered(ui) && consume(token)) {
          view.setUint32(ptr,view.getUint32(ptr,true)^bit,true);
          result = 1;
        }
        tree.add({role:'checkbox',key:token,label:text,disabled,
          checked:!!(view.getUint32(ptr,true)&bit),choose:choose(token)});
      }
      tree.leave();
    }
    tree.leave();
    return result;
  };

  return {
    name(ui,t,text) {
      const toggle = target(t,'toggle',text), activate = target(t,'activate',text);
      const action = t.cell.hidden || t.disabled ? 0 : consume(toggle) ? 1 : consume(activate) ? 2 : 0;
      const flags = core.web_tree_row(ui,action);
      t.row.selected = !!(flags&1);
      t.row.active = !!(flags&8);
      if (flags&2) {
        t.row.expanded = !!(flags&4);
        tree.add({role:'button',key:toggle,focusId:t.id,label:'Toggle '+text,expanded:t.row.expanded,
          disabled:t.disabled,choose:choose(toggle)});
      }
      tree.add({role:'button',key:activate,focusId:t.id,label:text,text,
        disabled:t.disabled,choose:choose(activate)});
    },
    navigate: navigation.attach,
    finish() {
      navigation.finish();
      previous = active;
      active = new Map();
      pending = retry;
      retry = undefined;
      if (pending) request();
    }
  };
}
