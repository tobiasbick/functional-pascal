// [Documentation](../../../docs/pascal/program-structure/compiler/web-widgets.md)

// CUI handles the vertical cursor, selection, text input and the first
// editor on Enter. Extend that cursor only on grids with cell actions.
export function gridNavigation(request,core) {
  const reveal = new Set();
  let columns = new Map(), submitted = new Set();

  function attach(table) {
    if (table.disabled) return;
    const rows = table.children.slice(1);
    const cells = rows.flatMap(row => row.children).filter(cell => !cell.hidden);
    const editors = cells.filter(cell => cell.editor && !cell.editor.disabled);
    if (!editors.length && !cells.some(cell => cell.disclosure)) return;
    const id = table.id;
    submitted.add(id);
    const draft = editors.findIndex(cell => cell.editor.role === 'textbox');
    if (draft >= 0) {
      const current = editors[draft];
      columns.set(id,current.colindex);
      current.editor.navigate = (key,shift) => {
        if (key !== 'Tab') return false;
        const next = editors[draft + (shift ? -1 : 1)];
        // At the edge of the submitted cells leave Tab traversal with CUI.
        if (!next || next.editor.role !== 'button') return false;
        next.editor.node.click();
        return true;
      };
      return;
    }

    const row = rows.find(row => row.active);
    if (!row) return;
    const visible = row.children.filter(cell => !cell.hidden);
    if (!visible.length) return;
    let current = visible.findIndex(cell => cell.colindex === columns.get(id));
    if (current < 0) current = Math.max(0,visible.findIndex(cell => cell.editor));
    const cell = visible[current];
    if (reveal.delete(id)) core.web_grid_reveal(core.web_context(),cell.colindex-1);
    row.active = false;
    cell.active = true;
    if (cell.editor) {
      table.focusDescription = cell.label;
    }
    table.keyshortcuts = 'ArrowLeft ArrowRight Enter F2';
    table.navigate = (key,shift) => {
      if (shift) return false;
      if (key === 'ArrowLeft' || key === 'ArrowRight') {
        current = Math.max(0,Math.min(visible.length-1,current + (key === 'ArrowRight' ? 1 : -1)));
        columns.set(id,visible[current].colindex);
        reveal.add(id);
        request();
        return true;
      }
      if (key !== 'Enter' && key !== 'F2') return false;
      const selected = visible[current];
      const action = selected.editor || (key === 'Enter' && selected.disclosure);
      if (action && !action.disabled) action.node.click();
      // Never let Enter on a read-only column edit another cell in this row.
      return true;
    };
  }
  return {
    attach,
    finish() {
      for (const id of columns.keys()) if (!submitted.has(id)) columns.delete(id);
      submitted = new Set();
      reveal.clear();
    }
  };
}
