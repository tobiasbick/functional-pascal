// [Documentation](../../../docs/pascal/program-structure/compiler/web-widgets.md)

import {accessibility} from './accessibility.mjs';
import {palette} from './palette.mjs';
import {choices} from './choices.mjs';
import {collections} from './collections.mjs';
import {observe} from './parts.mjs';
import {studio} from './studio.mjs';
import {conversation} from './conversation.mjs';
import {media} from './media.mjs';
import {charts} from './charts.mjs';
import {developer} from './developer.mjs';
import {diagnostics} from './diagnostics.mjs';
import {desktop} from './desktop.mjs';
import {keyframes} from './keyframes.mjs';
import {planning} from './planning.mjs';
import {storage} from './storage.mjs';
import {social} from './social.mjs';
import {drawing} from './drawing.mjs';
import {motion} from './motion.mjs';
import {fields} from './fields.mjs';
import {dates} from './dates.mjs';
import {actions} from './actions.mjs';
import {disclosure} from './disclosure.mjs';
import {feedback} from './feedback.mjs';
import {announcements} from './announcements.mjs';
import {upload} from '../avatar.mjs';

const decoder = new TextDecoder();

// Borrow captions and option labels from the pinned CUI ABI. Never read an editor value.
function caption(core,pointer,length) {
  if (!pointer) return '';
  const data = new Uint8Array(core.memory.buffer,pointer,
    Math.min(4096,length || 4096,core.memory.buffer.byteLength-pointer));
  const end = data.indexOf(0);
  if (end < 0) return length === data.length ? decoder.decode(data) : '';
  return decoder.decode(data.subarray(0,end));
}

function rect(core,id) {
  const area = core.malloc(16);
  if (!area) throw Error('Cannot read CUI rectangle');
  try {
    core.cui_get_rect(area,core.web_context(),id);
    return Array.from(new Float32Array(core.memory.buffer,area,4));
  } finally { core.free(area); }
}

// Decorate the CUI calls of one session. Match scoped IDs after submitting the whole frame.
export function controls(core, edit, options, pickers, signal, request, activate, enqueue) {
  const tree = accessibility(edit,signal,request,activate,enqueue);
  const imports = {...core};
  const targets = new Map(), retired = [];
  let photo;
  // Use short, fixed ASCII control names from the pinned CUI source.
  function withTag(tag,read) {
    if (tag.length > 32) throw Error('CUI control name too long');
    const p = core.web_text();
    const bytes = new Uint8Array(core.memory.buffer,p,tag.length+1);
    const saved = bytes.slice();
    for (let i=0;i<tag.length;i++) bytes[i] = tag.charCodeAt(i);
    bytes[tag.length] = 0;
    try { return read(p); }
    finally { bytes.set(saved); }
  }
  const abi = {
    core, caption:(pointer,length) => caption(core,pointer,length),
    label(kind,key,id,hint) {
      const [title,suffix] = caption(core,key).split('###',2);
      return options.label?.(kind,suffix ?? title,id) || hint || title || suffix;
    },
    part(seed,index) {
      // Borrow four bytes of the idle event buffer for CUI's indexed ID calculation.
      const p = core.web_text();
      const view = new DataView(core.memory.buffer);
      const saved = view.getUint32(p,true);
      view.setInt32(p,index,true);
      try { return core.cui__hash(p,4,seed); }
      finally { view.setUint32(p,saved,true); }
    },
    child(seed,tag) {
      return withTag(tag,p => core.cui__hash(p,tag.length,seed));
    },
    popupChild(ui,popup,tag) {
      core.cui_push_id_int(ui,popup);
      try { return withTag(tag,p => core.cui_make_id(ui,p)); }
      finally { core.cui_pop_id(ui); }
    },
    state(ui,id,minimum) {
      // Read the existing cui_state_entry. Requesting a different size from cui_state
      // would replace the control's own state. Never retain the pointer across frames.
      const entry = core.cui__state_entry(ui,id);
      const view = new DataView(core.memory.buffer);
      return view.getUint32(entry+36,true) >= minimum ? view.getUint32(entry+40,true) : 0;
    }
  };
  const clearChoice = choices(imports,tree,abi);
  const finishCollections = collections(imports,tree,abi,request);
  const watch = observe(imports,tree,abi,request);
  studio(watch,tree);
  conversation(watch,tree,abi);
  media(watch,tree);
  const finishCharts = charts(imports,watch,tree,abi);
  developer(watch,tree,abi);
  diagnostics(watch,tree,abi);
  desktop(watch,tree,abi);
  keyframes(watch,tree,abi);
  planning(watch,tree,abi);
  storage(watch,tree,abi,options.browse && (folder => {
    if (signal.aborted) return;
    const result = folder ? pickers.openFolder() : pickers.openFiles(-1,-1);
    result.catch(error => options.onFileError?.(error));
  }));
  const finishSocial = social(watch,tree,abi);
  watch('web_swatch',w => {
    const [key,title,selected] = w.values;
    if (w.choose(w.scope,0,{label:w.name(key,abi.caption(title)),pressed:!!selected})) return 1;
  },{layout:false});
  const finishDrawing = drawing(watch,tree,abi);
  let fileLabel;
  const ui = imports.web_ui;
  imports.web_ui = (op,arg,p,n) => {
    if (op !== 12) return ui(op,arg,p,n);
    fileLabel = caption(core,p,n);
    return 0;
  };
  motion(watch,tree,abi);
  fields(watch,tree,abi);
  dates(watch,tree,abi);
  const finishActions = actions(watch,tree,abi);
  disclosure(watch,tree,abi);
  feedback(watch,tree,abi);
  announcements(imports,tree,abi,options);
  for (const kind of ['label','text_ex','heading']) {
    const name = 'cui_' + kind;
    imports[name] = (ui,key,arg) => {
      const result = core[name](ui,key,arg);
      const label = caption(core,key);
      if (label) tree.add(kind === 'heading' ? {label,role:'heading',level:arg} : {label});
      return result;
    };
  }
  for (const kind of ['sheet','dialog']) {
    const begin = 'cui_' + kind + '_begin', end = 'cui_' + kind + '_end';
    imports[begin] = (ui,key,...args) => {
      const active = core[begin](ui,key,...args);
      if (active) tree.begin(caption(core,key).split('###')[0]);
      return active;
    };
    imports[end] = ui => { tree.end(); core[end](ui); };
  }
  const clearPalette = palette(imports,tree,abi,options);
  for (const kind of ['button','icon_button','checkbox','switch','radio','chip','slider',
    'input','textarea','search','dropzone','avatar_upload']) {
    const avatar = kind === 'avatar_upload';
    const name = 'cui_' + kind + (avatar ? '' : '_ex');
    imports[name] = (ui,key,...args) => {
      const available = avatar && photo && core.cui_dropped_file_count(ui);
      let result = core[name](ui,key,...args);
      const id = core.cui_last_id(ui);
      const field = ['input','textarea','search'].includes(kind);
      const zone = kind === 'dropzone';
      const opts = field ? args[2] : args.at(-1);
      const view = new DataView(core.memory.buffer);
      const option = offset => opts ? caption(core,view.getUint32(opts+offset,true)) : '';
      const flag = offset => !!opts && !!view.getUint8(opts+offset);
      const [title,keyText] = caption(core,key).split('###',2);
      const file = kind === 'checkbox' && title === '##pick' && fileLabel;
      if (file) fileLabel = undefined;
      const label = options.label?.(kind,keyText ?? title,id) || file ||
        ((field || zone) && option(4)) || (field && option(8)) ||
        (kind === 'icon_button' && option(24)) || (avatar && caption(core,args[0])) || title || keyText;
      const item = {id,label,role:'button',action:true,disabled:!!core.cui_is_disabled(ui)};
      if (field) {
        item.action = false;
        item.role = kind === 'search' ? 'searchbox' : 'textbox';
        item.multiline = kind === 'textarea';
        if (flag(24)) item.secret = 'password';
        item.disabled ||= flag(25);
        item.readonly = flag(28);
      } else if (['checkbox','switch','radio','chip'].includes(kind)) {
        item.disabled ||= flag(8);
        if (kind === 'chip') item.pressed = !!view.getUint8(args[0]);
        else {
          item.role = kind;
          item.checked = kind === 'radio' ? view.getInt32(args[0],true) === args[1] :
            flag(9) ? 'mixed' : !!view.getUint8(args[0]);
        }
      } else if (kind === 'slider') {
        item.role = 'slider';
        item.action = false;
        item.min = args[1];
        item.max = args[2];
        item.value = view.getFloat32(args[0],true);
        item.disabled ||= flag(16);
      } else if (zone || avatar) {
        if (!item.disabled) targets.set(id,avatar);
        if (available && photo.id === id && !core.cui_dropped_file_count(ui) &&
            caption(core,core.cui_dropped_file(ui,0)) === photo.name) {
          const image = photo;
          photo = undefined;
          try {
            const previous = upload(core,ui,args[1],image);
            if (previous) retired.push(previous);
            if (!result) result = 1;
            request();
          } catch (error) { options.onFileError?.(error); }
        }
        if (result === -1 && options.browse) {
          const accept = avatar ? 'png;jpg;jpeg;bmp;gif' : option(16);
          const [x,y,w,h] = rect(core,id);
          if (w > 0 && h > 0) queueMicrotask(() => {
            if (!signal.aborted) pickers.openFiles(x+w/2,y+h/2,accept,id).catch(error => options.onFileError?.(error));
          });
        }
      } else item.disabled ||= flag(20) || flag(21);
      if (id && label) tree.add(item);
      return result;
    };
  }
  return {
    imports, mount:tree.mount,
    target(x,y) {
      for (const [id,avatar] of targets) {
        const [left,top,w,h] = rect(core,id);
        if (x >= left && y >= top && x < left+w && y < top+h) return {id,avatar};
      }
    },
    stage(image) { photo = image; },
    before() { targets.clear(); tree.before(core); },
    update() {
      photo = undefined;
      clearChoice();
      finishCollections();
      finishCharts();
      finishSocial();
      fileLabel = undefined;
      finishDrawing();
      finishActions();
      watch.finish();
      clearPalette();
      const owner = core.cui_focused_id(core.web_context());
      tree.update(owner);
      return owner;
    },
    presented() {
      // The submitted draw list can still contain the old avatar.
      for (const texture of retired) core.cui_image_destroy(core.web_context(),texture);
      retired.length = 0;
    }
  };
}
