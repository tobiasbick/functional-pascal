// [Documentation](../../docs/pascal/program-structure/compiler/web.md)

import {bytes} from './core.mjs';

// Decode a user-selected raster in the browser. Retain at most a 1024-pixel thumbnail.
export async function thumbnail(file,id) {
  if (file.size > 16 * 1024 * 1024) throw RangeError('Avatar file too large');
  const bitmap = await createImageBitmap(file);
  try {
    const longest = Math.max(bitmap.width,bitmap.height);
    if (!longest || longest > 4096) throw RangeError('Invalid avatar dimensions');
    const scale = Math.min(1,1024/longest);
    const canvas = document.createElement('canvas');
    const width = canvas.width = Math.max(1,Math.round(bitmap.width*scale));
    const height = canvas.height = Math.max(1,Math.round(bitmap.height*scale));
    const ctx = canvas.getContext('2d');
    ctx.drawImage(bitmap,0,0,width,height);
    return {id,name:file.name,width,height,rgba:ctx.getImageData(0,0,width,height).data};
  } finally { bitmap.close(); }
}

// Replace the texture at slot in ui only after core accepts the decoded RGBA image.
// Return the old texture for disposal after presentation.
export function upload(core,ui,slot,{width,height,rgba}) {
  const pointer = core.malloc(rgba.length);
  if (!pointer) throw Error('Cannot allocate avatar pixels');
  try {
    bytes(core.memory,pointer,rgba.length).set(rgba);
    const texture = core.cui_image_create(ui,width,height,pointer);
    if (!texture) throw Error('Cannot create avatar');
    const view = new DataView(core.memory.buffer);
    const previous = view.getUint32(slot,true);
    view.setUint32(slot,texture,true);
    return previous;
  } finally { core.free(pointer); }
}
