// [Documentation](../../../docs/pascal/program-structure/compiler/web-widgets.md)

import {slides} from './slides.mjs';
import {pictures} from './pictures.mjs';

// Publish the source text once. Discard animated glyphs and repeated copies
// of the ticker instead of announcing the same item on every frame.
export function social(watch,tree,abi) {
  const {caption} = abi;
  slides(watch,tree);
  const finish = pictures(watch,tree);

  watch('chat_message_ex chat_divider typing_indicator',w => {
    const [key,opts] = w.values;
    const text = caption(key);
    if (w.kind === 'chat_divider') tree.add({role:'separator',label:text});
    else if (w.kind === 'typing_indicator') tree.add({role:'status',text:text ? text+' is typing' : 'Typing'});
    else {
      const author = opts && w.title(opts+8);
      const time = opts && w.title(opts+12);
      const status = opts && w.title(opts+16);
      tree.add({role:'article',label:[author,time].filter(Boolean).join(', ') || 'Message',
        text,description:status || undefined});
    }
  },{layout:false});

  watch('comment_ex',w => {
    const [key,author,text,opts] = w.values;
    const title = caption(author);
    const likes = opts && w.read(opts+12);
    const liked = opts && w.read(opts+16);
    const details = opts ? [w.title(opts+4),w.title(opts+24),w.view.getUint8(opts+20) && 'Edited'] : [];
    tree.enter({role:'article',key:w.scope,label:title || w.name(key),
      description:details.filter(Boolean).join(', ') || undefined});
    tree.add({text:caption(text)});
    w.show(w.controls[0],{label:'Like',pressed:!!(liked && w.view.getUint8(liked)),
      description:likes ? w.read(likes)+' likes' : undefined});
    w.show(w.controls[1],{label:'Reply'});
    tree.leave();
  });

  watch('presence ticker_ex',w => {
    const [,items,count] = w.values;
    w.page(count,i => {
      const p = items+16*i;
      const name = w.title(p);
      if (w.kind === 'presence')
        tree.add({text:name+(w.view.getUint8(p+12) ? ', idle' : ', online')});
      else {
        const delta = w.view.getFloat32(p+8,true);
        tree.add({text:[name,w.title(p+4),delta && (delta>0 ? '+' : '')+Number(delta.toPrecision(4))]
          .filter(Boolean).join(' ')});
      }
    });
  },{layout:false});

  watch('counter_ex',w => {
    const [,value,opts] = w.values;
    const prefix = opts ? w.title(opts+4).replace(/%\.0f$/,'') : '';
    const text = opts && w.view.getUint8(opts+20) ?
      value.toLocaleString('en-US',{maximumFractionDigits:0}) : value.toFixed(0);
    tree.add({role:'status',label:w.name(),text:prefix+text});
  },{layout:false});
  return finish;
}
