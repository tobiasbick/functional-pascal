// [Documentation](../../../docs/pascal/program-structure/compiler/web-widgets.md)

// Read the public captions and nested targets of one allowlisted CUI call.
// A widget can have text, several independently focused controls and a field.
// Never retain a pointer into this frame in an event handler.
function parts(core,ui,first,caption,layer) {
  const count = core.web_node_count(ui)-first;
  const ptr = core.web_parts(ui,first,layer);
  if (!ptr) return [];
  const view = new DataView(core.memory.buffer);
  const owners = [], result = [];
  for (let i=0;i<count;i++) {
    const p = ptr+i*24;
    const parent = owners[view.getInt32(p,true)];
    const flags = view.getUint32(p+8,true);
    if (flags & 32) continue;
    const popup = view.getInt32(p+16,true);
    const title = caption(view.getUint32(p+12,true),view.getUint32(p+20,true));
    if (flags & 3) {
      const field = !!(flags&8);
      const item = {index:first+i,id:view.getInt32(p+4,true),label:title,role:field ? 'textbox' : 'button',
        disabled:!!(flags&4),action:!field,focusable:!!(flags&1),popup};
      if (field) item.multiline = !!(flags&16);
      result.push(item);
      owners[i] = item;
    } else {
      owners[i] = parent;
      if (!title) continue;
      if (!parent) result.push({text:title,popup});
      else if (parent.role !== 'textbox') parent.label = [parent.label,title].filter(Boolean).join(' ');
    }
  }
  return result;
}

// Wrap each named import once. CUI returns a large structure through a
// leading output pointer. All other calls start with the session context.
export function observe(imports,tree,abi,request) {
  const {core,caption,label,state} = abi;
  let choice, adjustment, command, card;
  let pages = new Map(), visible = new Map();
  const watch = (names,describe,{layout=true,submit}={}) => {
    for (const kind of names.split(' ')) {
      const name = 'cui_'+kind;
      imports[name] = (...args) => {
        const ui = core.web_context();
        const indirect = args[0] !== ui;
        const values = args.slice(indirect ? 2 : 1);
        // A container may disable its children while its trigger stays live.
        const disabled = !!core.cui_is_disabled(ui);
        const first = layout && core.web_node_count(ui);
        const layer = core.web_layer_id(ui);
        // A menu pushes another ID scope before its begin call returns.
        const popup = kind === 'popover_begin' || kind === 'hover_card_begin' || kind === 'confirm_popover_ex';
        const anchor = popup ? tree.anchor(core.cui_last_id(ui)) : undefined;
        const opener = popup || kind === 'menu_begin' || kind === 'user_menu_begin' || kind === 'context_menu_begin';
        const outer = opener && core.cui_make_id(ui,values[0]);
        if (kind === 'hover_card_begin') {
          // A closing popup submits disabled children during its fade. Toggle
          // from the live anchor before CUI enters that outgoing layer.
          if (card && card.scope === outer && card.layer === layer && card.anchor === anchor?.id) {
            if (!disabled && !anchor?.disabled) core.web_toggle_card(ui,outer ^ 0x4c4d);
            card = undefined;
          }
          core.web_prepare_card(ui,values[0]);
        }
        const scope = () => opener ? outer : core.cui_make_id(ui,values[0]);
        const armed = command && command.kind === kind && command.scope === scope() && command.layer === layer;
        if (armed) {
          core.web_activate(ui,command.id,command.popup || layer,command.clicks);
          command = undefined;
        }
        let result;
        try { result = (submit || core[name])(...args); }
        finally { if (armed) core.web_activate(ui,0,0,0); }
        const extra = kind === 'tour_ex' ? scope() ^ 0xca2d :
          kind === 'speed_dial_ex' ? scope() ^ 0xf10a7 : kind === 'selection_bar_ex' ? scope() : 0;
        const all = layout ? parts(core,ui,first,caption,extra) : [];
        const nodes = all.filter(x => !x.popup);
        const popups = all.filter(x => x.popup);
        const view = new DataView(core.memory.buffer);
        const read = p => view.getUint32(p,true);
        const title = p => caption(read(p));
        const controls = nodes.filter(x => x.focusable);
        const context = {
          ui,kind,values,result,anchor,output:indirect ? args[0] : 0,disabled,view,read,title,
          nodes,controls,popups,last:core.cui_last_id(ui),
          get scope() { return scope(); },
          toggleCard() { card = {scope:outer,layer,anchor:anchor?.id}; },
          name(pointer=values[0],hint) {
            return label(kind,pointer,pointer === values[0] ? scope() : core.cui_make_id(ui,pointer),hint);
          },
          // Limit the DOM for large data series. Drop the cursor when its
          // widget disappears and clamp it when the data set shrinks.
          page(count,render,{key=this.scope,label=this.name(),id}={}) {
            const size = 64;
            const path = kind+'/'+key;
            const start = Math.min(pages.get(path) || 0,Math.max(0,Math.ceil(count/size)-1)*size);
            const end = Math.min(start+size,count);
            tree.enter({role:'group',label,key,id,disabled,
              description:count>size ? (start+1)+'–'+end+' of '+count : undefined});
            let next = start;
            if (start && this.choose(key,'back',{label:'Previous data'})) next = start-size;
            for (let i=start;i<end;i++) render(i);
            if (end<count && this.choose(key,'next',{label:'Next data'})) next = end;
            if (next !== start) request();
            if (next) visible.set(path,next);
            tree.leave();
          },
          // A painted scrubber has no keyboard ID. Queue a relative step
          // and apply it against the current bounds on the next submission.
          range(group,index,properties,step) {
            const key = JSON.stringify([kind,group,index,properties.label]);
            const inactive = disabled || properties.disabled;
            tree.add({role:'slider',key,...properties,disabled:inactive,
              adjust:delta => { adjustment = {key,delta}; }});
            if (adjustment?.key !== key || inactive || core.cui__keys_covered(ui)) return;
            const {min,max,value} = properties;
            const next = Math.max(min,Math.min(max,value+step*adjustment.delta));
            adjustment = undefined;
            if (next !== value && Number.isFinite(next)) {
              // The native control has already been painted with the old
              // value. Present the committed model even on an idle surface.
              request();
              return next;
            }
          },
          // Keep only the scoped identity of the next native command.
          // Nested menu rows and disclosures are clickable without a Tab stop.
          command(item,properties={},clicks=1) {
            if (!item?.id) return;
            const {id,popup} = item;
            const action = {kind,scope:scope(),layer,id,popup,clicks};
            tree.add({role:'button',key:id,label:item.label,...properties,
              disabled:disabled || item.disabled || properties.disabled,choose:() => { command = action; }});
          },
          select(item,label) {
            if (!item) return;
            const popup = item.id ^ 0x5e1e;
            const rows = popups.filter(x => x.popup === popup && x.id);
            const owner = this.show(item,{role:'combobox',label,text:item.label,
              expanded:!!rows.length,haspopup:'listbox'});
            if (!rows.length) return;
            const nav = state(ui,popup ^ 0x4e4156,4);
            const highlighted = nav ? view.getInt32(nav,true) : -1;
            tree.enter({role:'listbox',key:popup,label,owner});
            rows.forEach((row,i) => this.command(row,{role:'option',text:row.label,
              selected:row.label === item.label,active:i === highlighted}));
            tree.leave();
          },
          choose(group,index,properties) {
            const key = JSON.stringify([kind,group,index,properties.label]);
            const inactive = disabled || properties.disabled;
            tree.add({role:'button',key,...properties,disabled:inactive,choose:() => { choice = key; }});
            if (choice !== key || inactive || core.cui__keys_covered(ui)) return false;
            choice = undefined;
            request();
            return true;
          },
          // Retain the CUI ID of each focusable subcontrol.
          show(item,properties={}) {
            if (!item) return;
            const node = {...item,...properties};
            node.disabled ||= disabled;
            if (node.label) tree.add(node);
            return node;
          }
        };
        return describe(context) ?? result;
      };
    }
  };
  watch.finish = () => {
    choice = adjustment = command = card = undefined;
    pages = visible;
    visible = new Map();
  };
  return watch;
}
