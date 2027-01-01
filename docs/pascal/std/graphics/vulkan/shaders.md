# Fixed shaders for textured quads

The [2D renderer](../../graphics.md) builds a vertex module and three fragment modules in [SPIR-V](https://registry.khronos.org/SPIR-V/specs/unified1/SPIRV.html) 1.0 with FPAS.
Each instruction starts with a word count and an [opcode](https://github.com/KhronosGroup/SPIRV-Headers/blob/main/include/spirv/unified1/spirv.hpp).
The remaining words contain IDs or literal operands. Both stages use the entry point `main`.

## Check the modules

Check the header, word counts, instruction shapes, result IDs, ID bounds and entry point.
Check the input and output variables, binding, storage classes and push constant offsets.
Check the types, operands and order of the distance calculation, including the derivative and clamp.
The checks apply to these fixed modules. They cannot validate arbitrary SPIR-V.
Copy the words into aligned `uint32` storage. Pass the byte count to
[`vkCreateShaderModule`](https://docs.vulkan.org/refpages/latest/refpages/source/VkShaderModuleCreateInfo.html).
Release each pair after pipeline creation. Release a partial pair on failure.

## Draw a sprite

The vertex shader uses `VertexIndex` to select a corner of the [instance rectangle](batches.md#buffer-layout).
Multiply each corner coordinate (0 or 1) by the corresponding span and add the origin.
Write `Position` with depth 0 and homogeneous coordinate 1.
The vertex outputs and fragment inputs use matching [locations](https://docs.vulkan.org/spec/latest/chapters/interfaces.html)
and the `Flat` decoration. They carry the destination data, signed source data and tint at locations 0, 1 and 2.
Both fractional fragment shaders also read wind displacement at location 3.
No interpolation changes the values across the two triangles.

The fragment shader reads `FragCoord` with an upper-left origin.
It samples one combined image and sampler at set 0, binding 0. It writes color at location 0.
The [pipeline layout](textures.md) reserves 24 bytes of fragment push constants.
The integer shader uses pairs of signed 32-bit integers. The fractional shaders use `float32` for the origin and step.

| Byte offset | X and Y values |
| --- | --- |
| 0 | Drawable origin of grid pixel (0, 0) |
| 8 | Drawable pixels per world pixel, equal to scale times zoom |
| 16 | Full texture size in texels |

### Nearest sampling in Fit

Truncate the positive fragment center to a drawable pixel. Subtract the grid origin.
Divide by the world pixel step and add the translation. This gives a local world pixel for each axis.
Select the texel at the center of that pixel.

```text
local  = (pixel - origin) div step + translation
sample = ((2 * local + 1) * sourceSize) div (2 * destinationSize)
texel  = sourceOrigin + sample
```

On a flipped axis, start at the last source texel and negate the source size.
Signed division truncates toward zero. It gives the negative of the original sample offset, including exact center ties.
The local pixel is inside the original destination even after clipping.
The size limits keep the integer numerator below 2³¹.
The resulting texel stays within the selected atlas rectangle.
Normalize its center by the texture size and use [nearest filtering](https://docs.vulkan.org/spec/latest/chapters/samplers.html)
at mip level zero with clamp-to-edge addressing.

### Linear sampling in Fit and both filters in Cover

Keep the fractional part of the drawable pixel center. For a sprite without wind displacement, compute each axis as follows.

```text
local = (fragmentCenter - origin) / step + translation
texel = sourceOrigin + (local / destinationSize) * sourceSize
uv    = texel / textureSize
```

On a flipped axis, start at the far edge of the source rectangle and negate the source size.
For wind displacement, subtract the horizontal offset at the current height from the local X coordinate before sampling.
The [bound sampler](textures.md#choose-a-sampler) selects a single texel or interpolates four neighbors at mip level zero.
At 1:1, an aligned fragment center maps to a texel center with either filter.

## Reconstruct distance coverage

For `Shader.Sdf`, use the fractional coordinates in both `Fit` and `Cover`.
Sample the [distance image](../truetype.md#scale-text-with-a-distance-field) with linear filtering.
Subtract the midpoint from alpha. Use `OpFwidth` to estimate the distance change across a screen pixel.
Use ordered comparisons and `OpSelect` for the minimum width and the two coverage limits.

```text
distance = sample.a - 0.5
width = max(fwidth(distance), 0.0001)
coverage = clamp(distance / width + 0.5, 0, 1)
source = (tint.rgb, tint.a * coverage)
```

The shader ignores sampled RGB. Its output uses the same straight-alpha blend factors as a color sprite.
Select the blend mode independently. Use source-over for text.

## Blend in linear light

Accept straight alpha in color textures and in the linear clear color.
Multiply the clear RGB values by the clear alpha before the render pass.
Decode sRGB texture samples to linear RGB. Keep alpha linear.
For `Shader.Sprite`, multiply all four sample channels by their tint components.
Use the resulting straight RGB and alpha in the following source-over equations.

```text
outRGB = sourceRGB * sourceAlpha + destinationRGB * (1 - sourceAlpha)
outA   = sourceAlpha             + destinationA   * (1 - sourceAlpha)
```

For additive sprites, replace the destination RGB weight with 1.
Keep the same alpha equation. A bright additive result can exceed its alpha.
The normalized attachment limits stored channels to the range from 0 to 1.

Use a blendable sRGB attachment with the sRGB nonlinear presentation color space.
The [framebuffer operations](https://docs.vulkan.org/spec/latest/chapters/framebuffer.html) decode the destination RGB before blending
and encode the result for storage. Reject unsupported formats and color spaces.
See [pixel comparisons](../testing.md) for the rounding limits.

## Triangle pipelines

Sprites, meshes and the UI overlay share pipeline setup and module cleanup.
Single sprites use a triangle strip. Batches, meshes and the UI use triangle lists.
Check the SPIR-V version, instruction boundaries and entry point stage before creating the first module.
The [mesh layout](batches.md#triangle-lists) supplies texture coordinates, tint, material and reflection data.
With zero roughness, the fragment shader mixes the tinted sample toward white by the product of `Sheen` and the three linear texture channels.
With positive roughness, it combines ambient light with a directional light.
The direct term uses Lambert diffuse reflection, the GGX normal distribution, Schlick-Smith masking and Schlick Fresnel reflectance.
The shader estimates normals from texture brightness gradients and uses wave normals on water.
It compresses bright highlights and reduces their intensity on dark outlines. Both paths preserve texture and tint alpha.

Mesh colors use straight alpha. The UI shader produces premultiplied colors.
Both use source-over blending with the corresponding source weight.

## Water reflections

Submit a second copy of the water triangle for each candidate vertical plane, from far to near.
Set the same atlas origin `U`, `V` and spans `Ray.Du`, `Ray.Dv` at each vertex.
The rectangle must stay inside the texture. A negative horizontal span mirrors the image.
Set `Ray.Aspect` to the width divided by the projected height. Zero disables the ray.
Set `Ray.Base` to the fraction of the projected height above the waterline.

At each corner, supply the horizontal distance from the left edge in `Ray.X` and the signed ground distance from the plane in `Ray.Depth`.
Measure both in plane widths. Use a projection factor of 0.6 on the ground and 0.8 vertically.
Supply the same wave phases as the water surface.

The fragment shader reflects an orthographic eye ray around the filtered wave normal.
It divides the signed depth by the forward component of the ray to find the intersection.
Hits behind the origin or outside the plane have zero opacity. Other hits use texture alpha, distance and a Fresnel weight.
The shader traces one bounce against parallel planes. It uses standard Vulkan fragment instructions and requires no ray tracing extension.

## UI pipeline shaders

The [Vulkan UI pipeline](../vulkan.md#present-a-ui-draw-list) generates two SPIR-V 1.0 modules using `GLSL.std.450`.
They consume 64-byte `UiVertex` attributes and 16-byte push constants (`viewport` width and height plus an `srgb` target flag).
The fragment shader handles all six CUI modes: `TEXT` (0), `RRECT` (1), `SHADOW` (2), `IMAGE` (3), `SOLID` (4) and `DITHER` (5).
When targeting an sRGB attachment (`R8G8B8A8_SRGB` or `B8G8R8A8_SRGB`), the shader decodes sRGB color and `RGBA8` image samples to linear light before premultiplied source-over blending.
UNORM targets keep direct sRGB-encoded values.
The scissor uses the same scale as the vertices when the target size differs from the draw list size.
Empty clip rectangles produce no pixels, even at fractional coordinates.
The GPU buffer holds vertices followed by indices.
For a deferred frame, the GUI host copies the commands before both arrays so texture handles stay aligned.

## Source

- [UI draw list and color conversion helpers](../../../../../src/fpas/std/graphics/vulkan/ui/model.fpas)
- [UI buffer validation, clipping and readback limits](../../../../../src/fpas/std/graphics/vulkan/ui/geometry.fpas)
- [UI vertex and fragment SPIR-V builder](../../../../../src/fpas/std/graphics/vulkan/ui/shaders.fpas)
- [UI graphics pipeline and offscreen readback](../../../../../src/fpas/std/graphics/vulkan/ui/pipeline.fpas)

- [Instruction shapes and interface checks](../../../../../src/fpas/std/graphics/vulkan/spirv.fpas)
- [Vertex and fragment instructions](../../../../../src/fpas/std/graphics/vulkan/shaders.fpas)
- [Material shading and water rays](../../../../../src/fpas/std/graphics/vulkan/mesh/lighting.fpas)
- [Material and reflection bounds tests](../../../../../tests/fpas/std/graphics/material.fpas)
- [Mesh shader instructions](../../../../../src/fpas/std/graphics/vulkan/mesh/shaders.fpas)
- [Shared graphics pipeline and blend state](../../../../../src/fpas/std/graphics/vulkan/triangles.fpas)
- [Shader module creation and release](../../../../../src/fpas/std/graphics/vulkan/modules.fpas)
- [Sprite pipeline pairs](../../../../../src/fpas/std/graphics/vulkan/pipeline.fpas)
- [Wind displacement checks](../../../../../tests/fpas/std/graphics/wind.fpas)
