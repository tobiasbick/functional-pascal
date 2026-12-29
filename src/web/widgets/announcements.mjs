// [Documentation](../../../docs/pascal/program-structure/compiler/web-widgets.md)

// Announce status and navigation using the captions submitted in this frame.
export function announcements(imports,tree,{core,caption,label,part},options) {
  imports.cui_progress_ex = (ui,value,opts) => {
    core.cui_progress_ex(ui,value,opts);
    const view = new DataView(core.memory.buffer);
    const title = opts && caption(view.getUint32(opts+16,true));
    tree.add({role:'progressbar',label:options.label?.('progress',title || '',0) || title || 'Progress',
      min:0,max:1,value:opts && view.getUint8(opts+4) ? undefined : value});
  };
  imports.cui_progress_ring = (ui,key,value,size) => {
    core.cui_progress_ring(ui,key,value,size);
    tree.add({role:'progressbar',label:label('progress_ring',key,0),min:0,max:1,value});
  };
  imports.cui_meter = (ui,key,value,max,unit) => {
    core.cui_meter(ui,key,value,max,unit);
    const suffix = caption(unit);
    tree.add({role:'meter',label:label('meter',key,0),min:0,max,value,
      valuetext:suffix ? value + ' / ' + max + ' ' + suffix : undefined});
  };
  imports.cui_badge_ex = (ui,key,opts) => {
    core.cui_badge_ex(ui,key,opts);
    tree.add({label:caption(key)});
  };
  imports.cui_alert_ex = (ui,key,opts) => {
    const keep = core.cui_alert_ex(ui,key,opts);
    if (keep) {
      const view = new DataView(core.memory.buffer);
      const text = label('alert',key,0);
      const detail = opts && caption(view.getUint32(opts+4,true));
      tree.add({role:'alert',text:detail ? text + ' ' + detail : text});
      if (opts && view.getUint8(opts+16)) {
        const id = core.cui_last_id(ui);
        tree.add({role:'button',id,action:true,disabled:!!core.cui_is_disabled(ui),
          label:options.label?.('dismiss',text,id) || 'Dismiss ' + text});
      }
    }
    return keep;
  };
  imports.cui_status_button_ex = (ui,key,status,opts) => {
    const id = core.cui_make_id(ui,key);
    const result = core.cui_status_button_ex(ui,key,status,opts);
    const view = new DataView(core.memory.buffer);
    const hint = opts && status && caption(view.getUint32(opts+4*status,true));
    tree.add({role:'button',id,action:true,disabled:!!status || !!core.cui_is_disabled(ui),
      label:label('status_button',key,id,hint)});
    return result;
  };
  imports.cui_nav_section = (ui,key) => {
    core.cui_nav_section(ui,key);
    tree.add({role:'heading',level:2,label:caption(key)});
  };
  imports.cui_nav_item_ex = (ui,key,opts) => {
    const id = core.cui_make_id(ui,key) ^ 0x4a570005;
    const result = core.cui_nav_item_ex(ui,key,opts);
    const view = new DataView(core.memory.buffer);
    tree.add({role:'link',id,label:label('nav_item',key,id),disabled:!!core.cui_is_disabled(ui),
      action:true,current:opts && view.getUint8(opts+12) ? 'page' : undefined,
      description:opts && caption(view.getUint32(opts+8,true)) || undefined});
    return result;
  };
  imports.cui_breadcrumb = (ui,items,count) => {
    const result = core.cui_breadcrumb(ui,items,count);
    const view = new DataView(core.memory.buffer);
    tree.enter({role:'navigation',label:options.label?.('breadcrumb','',0) || 'Breadcrumb'});
    for (let i=0;i<count;i++) {
      const key = view.getUint32(items+4*i,true);
      if (i === count-1) tree.add({current:'page',label:caption(key)});
      else {
        const id = core.cui_make_id(ui,key);
        tree.add({role:'link',id,label:label('breadcrumb_item',key,id),action:true,
          disabled:!!core.cui_is_disabled(ui)});
      }
    }
    tree.leave();
    return result;
  };
  imports.cui_theme_toggle = ui => {
    const result = core.cui_theme_toggle(ui);
    const id = core.cui_last_id(ui);
    tree.add({id,role:'button',action:true,label:options.label?.('theme_toggle','',id) || 'Dark theme',
      pressed:!!core.cui_get_theme_mode(ui),disabled:!!core.cui_is_disabled(ui)});
    return result;
  };
  imports.cui_theme_switcher = (ui,mode,system) => {
    const result = core.cui_theme_switcher(ui,mode,system);
    const id = core.cui_last_id(ui);
    const selected = new DataView(core.memory.buffer).getInt32(mode,true);
    tree.enter({role:'radiogroup',key:id,label:options.label?.('theme_switcher','',id) || 'Theme'});
    for (let i=0;i<(system ? 3 : 2);i++) {
      const name = ['Light','Dark','System'][i];
      const target = part(id,i);
      tree.add({role:'radio',id:target,label:options.label?.('theme',name,target) || name,
        action:true,checked:selected === i,disabled:!!core.cui_is_disabled(ui)});
    }
    tree.leave();
    return result;
  };
}
