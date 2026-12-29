// [Documentation](../../../docs/pascal/program-structure/compiler/web-widgets.md)

import {gridControls} from './grid.mjs';

// Read only submitted rows. The FPAS row callback still controls virtualization.
// Column sizes and field offsets follow the pinned CUI wasm32 layouts.
export function collections(imports,tree,abi,request) {
  const {core,caption,label,part} = abi;
  const tables = [];
  const controls = gridControls(imports,tree,abi,request,() => tables.at(-1));

  function closeRow(t) {
    if (t.cell) tree.leave();
    if (t.row) tree.leave();
    t.cell = t.row = undefined;
    t.cells = 0;
  }
  function nextCell(t) {
    if (t.cell) tree.leave();
    const hidden = !!(t.hidden & (1 << t.cells));
    t.cell = {role:t.table.role === 'table' ? 'cell' : 'gridcell',colindex:++t.cells,hidden};
    tree.enter(t.cell);
  }

  for (const prefix of ['cui_table_', 'cui_data_grid_', 'cui_tree_table_']) {
    const grid = prefix !== 'cui_table_', files = prefix === 'cui_tree_table_';
    const begin = prefix + 'begin_ex', row = prefix + 'row', cell = prefix + 'cell', end = prefix + 'end';
    imports[begin] = (ui,key,columns,count,...args) => {
      const id = core.cui_make_id(ui,key);
      const result = core[begin](ui,key,columns,count,...args);
      if (!files && !result) return result;
      const opts = args.at(-1);
      const view = new DataView(core.memory.buffer);
      const sort = opts && view.getUint32(opts + (grid ? 28 : 4),true);
      const selected = opts && grid && !files && view.getUint32(opts+24,true);
      const selectable = !!(opts && !grid && view.getUint8(opts+18));
      const disabled = !!core.cui_is_disabled(ui);
      const title = label(files ? 'treegrid' : grid ? 'grid' : 'table',key,id);
      const table = {role:files ? 'treegrid' : grid || selectable ? 'grid' : 'table',label:title,
        colcount:count,key:id};
      const hidden = grid && core.web_grid_hidden(ui), titles = [];
      if (grid) {
        table.id = id;
        table.disabled = disabled;
        table.rowcount = core.web_grid_count(ui) + 1;
        if (selected || files) table.multiselectable = true;
      }
      tree.enter(table);
      tree.enter({role:'row',rowindex:1});
      for (let i=0;i<count;i++) {
        const column = columns + i * (grid ? 24 : 20);
        const title = caption(view.getUint32(column,true));
        titles.push(title);
        if (hidden & (1 << i)) continue;
        const sortable = sort && view.getUint8(column + (grid ? 12 : 16));
        const header = {role:'columnheader',text:title,colindex:i+1,key:'column'+i};
        if (sortable) {
          header.id = part(id ^ (grid ? 0x4e1 : 0x4ead),i);
          header.action = true;
          header.disabled = disabled;
          if (view.getInt32(sort,true) === i)
            header.sort = view.getUint8(sort+4) ? 'descending' : 'ascending';
        }
        tree.add(header);
      }
      tree.leave();
      tables.push({id,table,selected,selectable,disabled,rows:0,cells:0,hidden,titles});
      return result;
    };
    imports[row] = (ui,...args) => {
      const result = core[row](ui,...args);
      const t = tables.at(-1);
      closeRow(t);
      if (files && result < 0) return result;
      const index = grid ? core.web_grid_row(ui) : t.rows;
      const item = {role:'row',key:'row'+(files ? result : index),rowindex:index+2};
      if (files) {
        item.level = 1 + core.cui_tree_table_depth(ui);
      } else if (grid) {
        if (t.selected) item.selected = !!new DataView(core.memory.buffer).getUint8(t.selected+index);
        item.active = core.web_grid_cursor(ui) === index;
      } else if (t.selectable) {
        item.id = part(t.id ^ 0x20b,index);
        item.action = true;
        item.disabled = t.disabled;
        item.selected = !!args[0];
      }
      tree.enter(item);
      t.row = item;
      t.rows++;
      return result;
    };
    if (files) {
      imports.cui_tree_table_name = (ui,key,icon) => {
        const t = tables.at(-1);
        nextCell(t);
        controls.name(ui,t,caption(key));
        core.cui_tree_table_name(ui,key,icon);
      };
      imports.cui_data_grid_cell_text = (ui,key) => {
        core.cui_data_grid_cell_text(ui,key);
        nextCell(tables.at(-1));
        tree.add({text:caption(key)});
      };
    } else imports[cell] = ui => {
      core[cell](ui);
      nextCell(tables.at(-1));
    };
    imports[end] = (...args) => {
      const t = tables.pop();
      if (grid && !files) {
        if (!t.editor) core.web_grid_cancel(args[0]);
        if (!core.cui__keys_covered(args[0])) controls.navigate(t.table);
      }
      const result = core[end](...args);
      closeRow(t);
      if (!grid) t.table.rowcount = t.rows + 1;
      tree.leave();
      return result;
    };
  }

  let depth = 0;
  imports.cui_tree_begin = (ui,key,open,opts) => {
    const result = core.cui_tree_begin(ui,key,open,opts);
    const id = core.cui_last_id(ui);
    const view = new DataView(core.memory.buffer);
    const leaf = !!opts && !!view.getUint8(opts+8);
    const item = {role:'treeitem',id,label:label('tree',key,id),level:depth+1,action:true,
      disabled:!!core.cui_is_disabled(ui)};
    if (leaf) item.selected = !!view.getUint8(opts+9);
    else item.expanded = !!open && !!view.getUint8(open);
    if (!depth) tree.enter({role:'tree',key:'tree'+id});
    if (result) {
      tree.enter(item);
      tree.enter({role:'group'});
      depth++;
    } else {
      tree.add(item);
      if (!depth) tree.leave();
    }
    return result;
  };
  imports.cui_tree_end = ui => {
    core.cui_tree_end(ui);
    tree.leave();
    tree.leave();
    if (!--depth) tree.leave();
  };
  return controls.finish;
}
