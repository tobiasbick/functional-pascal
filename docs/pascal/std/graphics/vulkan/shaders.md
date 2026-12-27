# Fixed shaders for textured quads

The [2D renderer](../../graphics.md) builds two fixed [SPIR-V](https://registry.khronos.org/SPIR-V/specs/unified1/SPIRV.html) 1.0 modules in FPAS.
Each instruction starts with a word count and an [opcode](https://github.com/KhronosGroup/SPIRV-Headers/blob/main/include/spirv/unified1/spirv.h).
The remaining words contain IDs or literal operands. Both stages use the entry point `main`.

## Check the modules

Check the header, word counts, instruction shapes, result IDs, ID bounds and entry point.
Check the input and output variables, binding, storage classes and push constant offsets.
The checks apply to these two fixed modules. They cannot validate arbitrary SPIR-V.
Copy the words into aligned `uint32` storage. Pass the byte count to
[`vkCreateShaderModule`](https://docs.vulkan.org/refpages/latest/refpages/source/VkShaderModuleCreateInfo.html).
Release both modules after pipeline creation. Release a partial pair on failure.

## Draw a sprite

The vertex shader uses `VertexIndex` to select a corner of the [instance rectangle](batches.md#buffer-layout).
Multiply each corner coordinate (0 or 1) by the corresponding span and add the origin.
Write `Position` with depth 0 and homogeneous coordinate 1.
The vertex outputs and fragment inputs use matching [locations](https://docs.vulkan.org/spec/latest/chapters/interfaces.html)
and the `Flat` decoration. They carry the destination data, signed source data and tint at locations 0, 1 and 2.
No interpolation changes the values across the two triangles.

The fragment shader reads `FragCoord` with an upper-left origin.
It samples one combined image and sampler at set 0, binding 0. It writes color at location 0.
The [pipeline layout](textures.md) reserves 24 bytes of fragment push constants.
Each member is a pair of signed 32-bit integers.

| Byte offset | X and Y values |
| --- | --- |
| 0 | Drawable origin of grid pixel (0, 0) |
| 8 | Drawable pixels per world pixel, equal to scale times zoom |
| 16 | Full texture size in texels |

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

## Blend in linear light

Accept straight alpha in input textures and in the linear clear color.
Multiply the clear RGB values by the clear alpha before the render pass.
Decode sRGB texture samples to linear RGB. Keep alpha linear.
Multiply all four sample channels by their tint components.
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

## UI pipeline shaders

The [Vulkan UI pipeline](../vulkan.md#present-a-ui-draw-list) generates two SPIR-V 1.0 modules using `GLSL.std.450`.
They consume 64-byte `UiVertex` attributes and 16-byte push constants (`viewport` width and height plus an `srgb` target flag).
The fragment shader handles all six CUI modes: `TEXT` (0), `RRECT` (1), `SHADOW` (2), `IMAGE` (3), `SOLID` (4) and `DITHER` (5).
When targeting an sRGB attachment (`R8G8B8A8_SRGB` or `B8G8R8A8_SRGB`), the shader decodes sRGB color and `RGBA8` image samples to linear light before premultiplied source-over blending.
UNORM targets keep direct sRGB-encoded values.

## Source

- [UI draw list and color conversion helpers](../../../../../src/fpas/std/graphics/vulkan/ui/model.fpas)
- [UI vertex and fragment SPIR-V builder](../../../../../src/fpas/std/graphics/vulkan/ui/shaders.fpas)
- [UI graphics pipeline and offscreen readback](../../../../../src/fpas/std/graphics/vulkan/ui/pipeline.fpas)

- [Instruction shapes and interface checks](../../../../../src/fpas/std/graphics/vulkan/spirv.fpas)
- [Vertex and fragment instructions](../../../../../src/fpas/std/graphics/vulkan/shaders.fpas)
- [Shader module creation and release](../../../../../src/fpas/std/graphics/vulkan/modules.fpas)
- [Graphics pipeline and blend state](../../../../../src/fpas/std/graphics/vulkan/pipeline.fpas)
