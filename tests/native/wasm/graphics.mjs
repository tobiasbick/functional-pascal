// [Documentation](../../../docs/pascal/program-structure/compiler/web.md)

import {webgl} from './webgl.mjs';

function check(value) {
  if (!value) throw Error('CUI texture or clip mismatch');
}

// Draw a synthetic indexed CUI quad with a clipped, translucent edge.
// Exercise atlas replacement, padded rows and fresh views after memory growth.
export function graphics() {
  const memory = new WebAssembly.Memory({initial:1});
  const gl = webgl(() => memory, () => {});
  check(gl?.active);
  const target = document.createElement('canvas');
  target.width = target.height = 8;
  const ctx = target.getContext('2d', {willReadFrequently:true});
  const {texture_create:create, texture_update:update, texture_destroy:destroy} = gl.hooks;
  const header = 64, vertices = 128, indices = 384, command = 416, pixels = 512;
  const words = (p, values) => new Uint32Array(memory.buffer, p, values.length).set(values);
  const bytes = (p, values) => new Uint8Array(memory.buffer, p, values.length).set(values);
  const floats = (p, values) => new Float32Array(memory.buffer, p, values.length).set(values);
  function quad(mode, id) {
    for (const [i, [x, y]] of [[0,0],[8,0],[8,8],[0,8]].entries()) {
      const p = vertices + i*64;
      floats(p, [x,y, 0.5,0.5, x-4,y-4, 4,4, 0,0,0,0, 0,mode]);
      bytes(p+56, [255,255,255,255]);
    }
    words(command+16, [id, 0, 6]);
    check(gl.present(ctx, header));
    const at = (x,y) => Array.from(ctx.getImageData(x,y,1,1).data);
    check(at(1,3)[3] === 0 && at(5,3)[3] === 0 && at(3,0)[3] === 0 && at(3,5)[3] === 0);
    return at(2,1);
  }
  try {
    words(header, [vertices,4,indices,6,command,1,8,8,0,1,0,0]);
    words(indices, [0,1,2,2,3,0]);
    floats(command, [2,1,3,4]);
    bytes(pixels, [255]);
    create(1,1,1,1,pixels);
    check(quad(0,0)[3] === 255);
    create(2,4,4,1,0);
    destroy(1);
    words(header+36,[2]);
    memory.grow(1);
    bytes(pixels,[128,128,0,0,128,128]);
    update(2,1,1,2,2,pixels,4);
    check(Math.abs(quad(0,0)[3] - 128) <= 1);
    bytes(pixels,[255,0,0,128]);
    create(3,1,1,4,pixels);
    const red = quad(3,3);
    check(red[0] === 255 && red[1] === 0 && Math.abs(red[3]-128) <= 1);
    destroy(3);
    bytes(pixels,[0,255,0,255]);
    create(3,1,1,4,pixels);
    const green = quad(3,3);
    check(green[0] === 0 && green[1] === 255 && green[3] === 255);
  } finally { gl.close(); }
}
