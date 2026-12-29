// [Documentation](../../../docs/pascal/program-structure/compiler/web-widgets.md)

const tones = ['Default','Light','Medium light','Medium','Medium dark','Dark'];

// Use CUI's filtered list, tone-specific glyphs and localized category names.
// Keep the keyboard cursor accessible even while the picker scrolls to it.
export function emoji(watch,tree,{core,caption}) {
  watch('emoji_picker_ex',w => {
    const [,opts] = w.values;
    const items = (w.controls.length ? w.controls : w.popups.filter(c => c.focusable)).slice();
    const grid = items.pop();
    if (!grid) return;
    const tone = opts && w.read(opts+28);
    const choice = tone ? w.read(tone) : 0;
    const label = w.name();
    tree.enter({role:'group',label,key:w.scope});
    if (items[0]?.role === 'textbox') {
      w.show(items.shift(),{role:'searchbox',label:'Search emoji'});
      if (tone) w.show(items.shift(),{label:'Skin tone',expanded:false,description:tones[choice]});
    } else if (tone && items.length >= tones.length) {
      for (const [i,name] of tones.entries())
        w.show(items.shift(),{label:name+' skin tone',pressed:choice === i});
    }
    const p = core.web_emojis(w.ui,grid.id,opts && w.view.getFloat32(opts+12,true));
    const view = new DataView(core.memory.buffer);
    const group = p ? view.getInt32(p+12,true) : -1;
    const start = 10-items.length;
    for (const [i,item] of items.entries())
      w.show(item,{label:caption(core.web_emoji_category(start+i)),pressed:start+i === group});
    const total = p && view.getInt32(p+4,true);
    const current = p ? view.getInt32(p+8,true) : -1;
    if (!total) tree.add({role:'status',text:p ? 'No emoji found' : 'Emoji unavailable'});
    tree.enter({id:grid.id,role:'listbox',label,disabled:grid.disabled || w.disabled});
    let picked = -1;
    for (let j=0;p && j<view.getInt32(p,true);j++) {
      const row = p+16+j*12;
      const i = view.getInt32(row,true);
      const text = caption(view.getUint32(row+4,true));
      const name = caption(view.getUint32(row+8,true));
      if (w.choose(grid.id,[i,text],{role:'option',label:name || text,text,
        focusId:grid.id,active:current === i,selected:current === i,posinset:i+1,setsize:total})) picked = i;
    }
    tree.leave();
    tree.leave();
    if (picked >= 0 && !w.result) return core.web_emoji_pick(w.ui,grid.id,picked,opts);
  });
}
