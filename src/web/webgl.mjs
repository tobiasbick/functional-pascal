// [Documentation](../../docs/pascal/program-structure/compiler/web.md)

import {bytes} from './core.mjs';
import {program} from './shaders.mjs';

// Create an optional WebGL2 presenter. memory() returns the current CUI memory.
// Notify the host through lost when the browser invalidates an idle context.
export function webgl(memory, lost) {
  const surface = document.createElement('canvas');
  const gl = surface.getContext('webgl2', {alpha:true, antialias:false, depth:false, stencil:false});
  if (!gl) return null;
  const textures = new Map(), retired = [];
  let active = true;
  let pipeline, vertices, indices, viewport;

  function collect() {
    for (const texture of retired) gl.deleteTexture(texture);
    retired.length = 0;
  }
  function close() {
    if (!active) return;
    active = false;
    surface.removeEventListener('webglcontextlost', onLoss);
    for (const item of textures.values()) gl.deleteTexture(item.texture);
    textures.clear();
    collect();
    if (vertices) gl.deleteBuffer(vertices);
    if (indices) gl.deleteBuffer(indices);
    if (pipeline) gl.deleteProgram(pipeline);
  }
  function onLoss() {
    close();
    lost();
  }
  function check() {
    if (gl.isContextLost() || gl.getError() !== gl.NO_ERROR) throw Error('WebGL2 unavailable');
  }

  try {
    surface.addEventListener('webglcontextlost', onLoss);
    pipeline = program(gl);
    gl.useProgram(pipeline);
    viewport = gl.getUniformLocation(pipeline, 'viewport');
    vertices = gl.createBuffer();
    indices = gl.createBuffer();
    if (!vertices || !indices) throw Error('Cannot allocate WebGL buffers');
    gl.bindBuffer(gl.ARRAY_BUFFER, vertices);
    gl.bindBuffer(gl.ELEMENT_ARRAY_BUFFER, indices);
    const sizes = [2,2,2,2,4,2,4,4];
    let offset = 0;
    for (const [index, count] of sizes.entries()) {
      const color = index >= 6;
      gl.enableVertexAttribArray(index);
      gl.vertexAttribPointer(index, count, color ? gl.UNSIGNED_BYTE : gl.FLOAT, color, 64, offset);
      offset += count * (color ? 1 : 4);
    }
    gl.enable(gl.BLEND);
    gl.blendFunc(gl.ONE, gl.ONE_MINUS_SRC_ALPHA);
    gl.disable(gl.DITHER);
    gl.pixelStorei(gl.UNPACK_ALIGNMENT, 1);
    check();
  } catch {
    close();
    return null;
  }

  // A texture upload can fail inside a WASM callback. Finish building the CUI frame
  // so the software renderer can consume it without replaying the input batch.
  function upload(fn) {
    return (...args) => {
      if (!active) return;
      try { fn(...args); check(); } catch { close(); }
    };
  }
  const hooks = {
    texture_create: upload((id, w, h, channels, pointer) => {
      if ((channels !== 1 && channels !== 4) || w <= 0 || h <= 0 || textures.has(id))
        throw Error('Invalid CUI texture');
      const texture = gl.createTexture();
      if (!texture) throw Error('Cannot allocate texture');
      const format = channels === 1 ? gl.RED : gl.RGBA;
      textures.set(id, {texture, format, channels, w, h});
      gl.bindTexture(gl.TEXTURE_2D, texture);
      for (const filter of [gl.TEXTURE_MIN_FILTER, gl.TEXTURE_MAG_FILTER])
        gl.texParameteri(gl.TEXTURE_2D, filter, gl.LINEAR);
      for (const axis of [gl.TEXTURE_WRAP_S, gl.TEXTURE_WRAP_T])
        gl.texParameteri(gl.TEXTURE_2D, axis, gl.CLAMP_TO_EDGE);
      gl.texImage2D(gl.TEXTURE_2D, 0, channels === 1 ? gl.R8 : gl.RGBA8, w, h, 0,
        format, gl.UNSIGNED_BYTE, pointer ? bytes(memory(), pointer, w*h*channels) : null);
    }),
    texture_update: upload((id, x, y, w, h, pointer, stride) => {
      const item = textures.get(id);
      const {texture, format, channels} = item;
      if (x < 0 || y < 0 || w < 1 || h < 1 || x+w > item.w || y+h > item.h ||
          stride < w*channels || stride % channels) throw Error('Invalid CUI upload');
      const data = bytes(memory(), pointer, (h-1)*stride + w*channels);
      gl.bindTexture(gl.TEXTURE_2D, texture);
      gl.pixelStorei(gl.UNPACK_ROW_LENGTH, stride/channels);
      gl.texSubImage2D(gl.TEXTURE_2D, 0, x, y, w, h, format, gl.UNSIGNED_BYTE, data);
      gl.pixelStorei(gl.UNPACK_ROW_LENGTH, 0);
    }),
    texture_destroy(id) {
      if (!active || !textures.has(id)) return;
      retired.push(textures.get(id).texture);
      textures.delete(id);
    }
  };

  function draw(target, address) {
    const mem = memory();
    const view = (p, size) => new DataView(bytes(mem, p, size).buffer, p >>> 0, size);
    const data = view(address, 48);
    const word = i => data.getUint32(i, true);
    const w = word(24), h = word(28);
    if (target.canvas.width !== w || target.canvas.height !== h) throw Error('Invalid CUI viewport');
    if (surface.width !== w || surface.height !== h) { surface.width = w; surface.height = h; }
    if (gl.drawingBufferWidth !== w || gl.drawingBufferHeight !== h) throw Error('Surface too large');
    gl.viewport(0, 0, w, h);
    gl.uniform2f(viewport, w, h);
    const alpha = data.getUint8(35)/255;
    const channel = i => data.getUint8(32+i)*alpha/255;
    gl.disable(gl.SCISSOR_TEST);
    gl.clearColor(channel(0), channel(1), channel(2), alpha);
    gl.clear(gl.COLOR_BUFFER_BIT);
    gl.bufferData(gl.ARRAY_BUFFER, bytes(mem, word(0), word(4)*64), gl.STREAM_DRAW);
    gl.bufferData(gl.ELEMENT_ARRAY_BUFFER, bytes(mem, word(8), word(12)*4), gl.STREAM_DRAW);
    gl.enable(gl.SCISSOR_TEST);
    const commands = view(word(16), word(20)*28);
    let bound = null;
    for (let i = 0; i < commands.byteLength; i += 28) {
      const x = commands.getFloat32(i,true), y = commands.getFloat32(i+4,true);
      const x0 = Math.floor(x), y0 = Math.floor(y);
      const x1 = Math.ceil(x + commands.getFloat32(i+8,true));
      const y1 = Math.ceil(y + commands.getFloat32(i+12,true));
      const first = commands.getUint32(i+20,true), count = commands.getUint32(i+24,true);
      if (!count || x1 <= x0 || y1 <= y0) continue;
      if (first + count > word(12)) throw Error('Invalid CUI indices');
      gl.scissor(x0, h-y1, x1-x0, y1-y0);
      const {texture} = textures.get(commands.getUint32(i+16,true) || word(36));
      if (texture !== bound) {
        gl.bindTexture(gl.TEXTURE_2D, texture);
        bound = texture;
      }
      gl.drawElements(gl.TRIANGLES, count, gl.UNSIGNED_INT, first*4);
    }
    check();
    target.save();
    try {
      target.globalCompositeOperation = 'copy';
      target.drawImage(surface, 0, 0);
    } finally { target.restore(); }
    collect();
    check();
  }

  return {hooks, close, get active() { return active; },
    present(target, address) {
      if (!active) return false;
      try { draw(target, address); return true; }
      catch { close(); return false; }
    }
  };
}
