// [Documentation](../../../docs/pascal/program-structure/compiler/web-widgets.md)

const colors = ['Neutral','Rose','Danger','Warning','Success','Teal','Info','Violet'];
const styles = ['Header','Title','Subtitle','Normal text'];
const align = ['Align left','Align center','Align right','Justify'];
const lists = ['Bulleted list','Numbered list','Checklist'];

// Bind the formatting toolbar, including open choices and delete confirmation.
export function formatting(watch,tree) {
  watch('format_bar_ex',w => {
    const [,format] = w.values;
    tree.enter({role:'toolbar',label:w.name(),key:w.scope});
    const shown = new Set();
    function menu(i,label,salt,labels,current) {
      const item = w.controls[i];
      if (!item) return;
      const id = item.id ^ salt;
      const rows = w.popups.filter(x => x.popup === id && x.id);
      shown.add(id);
      w.show(item,{label,expanded:!!rows.length,description:current,haspopup:'menu'});
      if (!rows.length) return;
      tree.enter({role:'menu',label,key:id});
      for (const [j,row] of rows.entries()) {
        const name = labels[j] || row.label;
        if (name) w.command(row,{role:current ? 'menuitemradio' : 'menuitem',
          label:name,checked:current ? name === current : undefined});
      }
      tree.leave();
    }
    menu(0,'Text color',0xc0105,colors);
    for (const [i,label] of ['Bold','Underline','Link'].entries())
      w.show(w.controls[i+1],{label,pressed:!!w.view.getUint8(format+4+i)});
    menu(4,'Text style',0x57713,styles,styles[w.read(format+8)]);
    tree.add({text:'Size '+w.view.getFloat32(format+12,true)});
    menu(5,'Alignment',0xa119,align,align[w.read(format+16)]);
    menu(6,'List',0x1157,lists,lists[w.read(format+20)-1] || 'No list');
    menu(7,'Delete',0xde1,[]);
    w.show(w.controls[8],{label:'More'});
    for (const item of w.popups) {
      if (!shown.has(item.popup) && item.id && item.label) w.command(item);
    }
    tree.leave();
  });
}
