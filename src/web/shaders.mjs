// [Documentation](../../docs/pascal/program-structure/compiler/web.md)

// Match the pinned CUI renderer's vertex layout and premultiplied shader modes.
const vertex = `#version 300 es
layout(location=0) in vec2 position;
layout(location=1) in vec2 texcoord;
layout(location=2) in vec2 local;
layout(location=3) in vec2 extent;
layout(location=4) in vec4 corners;
layout(location=5) in vec2 params;
layout(location=6) in vec4 color;
layout(location=7) in vec4 border;
uniform vec2 viewport;
out vec2 uv, relative;
flat out vec2 size, style;
flat out vec4 radii, edge;
out vec4 fill;
void main() {
  gl_Position = vec4((position / viewport * 2.0 - 1.0) * vec2(1,-1), 0, 1);
  uv = texcoord;
  // Interpolate the offset from screen coordinates. Reconstruct the pixel
  // center in the fragment shader to avoid rasterizer subpixel rounding.
  relative = local - position;
  size = extent;
  style = params;
  radii = corners;
  edge = border;
  fill = color;
}`;

const fragment = `#version 300 es
precision highp float;
precision highp int;
uniform sampler2D image;
uniform vec2 viewport;
in vec2 uv, relative;
vec2 point;
flat in vec2 size, style;
flat in vec4 radii, edge;
in vec4 fill;
out vec4 pixel;

float distanceToEdge() {
  vec2 sides = point.y < 0.0 ? radii.xy : radii.wz;
  float r = min(point.x < 0.0 ? sides.x : sides.y, min(size.x,size.y));
  vec2 q = abs(point) - size + r;
  return length(max(q,0.0)) + min(max(q.x,q.y),0.0) - r;
}

float shadow(float d) {
  float x = d / (max(style.x,0.01) * 1.41421356);
  float t = 1.0 / (1.0 + 0.3275911 * abs(x));
  float p = ((((1.061405429*t - 1.453152027)*t + 1.421413741)*t - 0.284496736)*t + 0.254829592)*t;
  return 0.5 * (1.0 - sign(x) * (1.0 - p * exp(-x*x)));
}

float threshold() {
  ivec2 pos = ivec2(mod(floor(uv), 8.0));
  int a = pos.x ^ pos.y, b = pos.y;
  int level = (a & 1)*32 + (b & 1)*16 + (a & 2)*4 + (b & 2)*2 + (a >> 2)*2 + (b >> 2);
  return (float(level) + 0.5) / 64.0;
}

vec4 premultiply(vec4 c) { return vec4(c.rgb * c.a, c.a); }

void main() {
  int mode = int(style.y + 0.5);
  vec4 base = premultiply(fill);
  if (mode == 0) { pixel = base * texture(image,uv).r; return; }
  if (mode == 4) { pixel = base; return; }
  point = relative + vec2(gl_FragCoord.x, viewport.y-gl_FragCoord.y);
  float d = distanceToEdge();
  float coverage = clamp(0.5 - d, 0.0, 1.0);
  if (mode == 1) {
    float inner = clamp(0.5 - d - max(style.x,0.0), 0.0, 1.0);
    pixel = base * inner + premultiply(edge) * (coverage - inner);
  } else if (mode == 2) {
    pixel = base * shadow(d);
  } else if (mode == 5) {
    float t = threshold();
    pixel = t >= style.x && t < fill.a ? premultiply(edge) * coverage : vec4(0);
  } else {
    pixel = base * premultiply(texture(image,uv)) * coverage;
  }
}`;

// Link the CUI program for gl. Release shader objects even if compilation fails.
export function program(gl) {
  const result = gl.createProgram();
  if (!result) throw Error('Cannot allocate WebGL program');
  try {
    for (const [type, source] of [[gl.VERTEX_SHADER, vertex], [gl.FRAGMENT_SHADER, fragment]]) {
      const shader = gl.createShader(type);
      if (!shader) throw Error('Cannot allocate WebGL shader');
      try {
        gl.shaderSource(shader, source);
        gl.compileShader(shader);
        if (!gl.getShaderParameter(shader, gl.COMPILE_STATUS)) throw Error(gl.getShaderInfoLog(shader));
        gl.attachShader(result, shader);
      } finally { gl.deleteShader(shader); }
    }
    gl.linkProgram(result);
    if (!gl.getProgramParameter(result, gl.LINK_STATUS)) throw Error(gl.getProgramInfoLog(result));
    return result;
  } catch (error) {
    gl.deleteProgram(result);
    throw error;
  }
}
