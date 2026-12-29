// [Documentation](../../../docs/pascal/program-structure/compiler/web-widgets.md)

// Match the pinned CUI palette on UTF-8 bytes. Only ASCII case folds. Each
// consecutive match increases the bonus, with three extra points at word starts.
const encoder = new TextEncoder();
const lower = byte => byte >= 65 && byte <= 90 ? byte+32 : byte;
function rank(title,query) {
  if (!query.length) return 0;
  const bytes = encoder.encode(title);
  let score = 0, index = 0, run = 0;
  for (const byte of query) {
    if (byte === 32) continue;
    while (index < bytes.length && lower(bytes[index]) !== lower(byte)) {
      index++;
      run = 0;
    }
    if (index === bytes.length) return -1;
    score += 1 + ++run + (!index || bytes[index-1] === 32 ? 3 : 0);
    index++;
  }
  return score;
}

// Expose the filtered command order, never the text inside the search editor.
export function palette(imports,tree,{core,caption},options) {
  let pending;
  imports.cui_command_palette = (ui,open,commands,count) => {
    const result = core.cui_command_palette(ui,open,commands,count);
    const view = new DataView(core.memory.buffer);
    if (!view.getUint8(open)) return result;
    const search = core.cui_command_palette_query(ui);
    const query = encoder.encode(caption(search));
    // The returned query starts cui__palette_state. Its 1024-byte field precedes the highlight.
    const highlight = view.getInt32(search+1024,true);
    const matches = [];
    for (let i=0;i<count;i++) {
      const base = commands+i*16;
      const title = caption(view.getUint32(base,true));
      const score = rank(title,query);
      if (score >= 0) matches.push({i,title,score,shortcut:caption(view.getUint32(base+12,true))});
    }
    if (query.length) matches.sort((a,b) => b.score-a.score);
    const disabled = !!core.cui_is_disabled(ui);
    if (!disabled && pending && matches.some(m => m.i === pending.i && m.title === pending.title)) {
      view.setUint8(open,0);
      return pending.i;
    }
    const label = options.label?.('palette','',0) || 'Commands';
    tree.begin(label);
    tree.enter({role:'listbox',label,focused:true});
    for (const [index,{i,title,shortcut}] of matches.entries()) {
      tree.add({role:'option',key:'command'+i,text:title,description:shortcut || undefined,
        active:index === highlight,selected:index === highlight,disabled,
        choose:() => { pending = {i,title}; }});
    }
    tree.leave();
    if (!matches.length) tree.add({role:'status',text:options.label?.('empty_palette','',0) || 'No results found'});
    tree.end();
    return result;
  };
  return () => { pending = undefined; };
}
