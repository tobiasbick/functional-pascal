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

## Draw one rectangle

The vertex shader uses `VertexIndex` to produce the four clip-space corners of a triangle strip.
It writes `Position`. The pipeline has no vertex attributes or vertex buffer.
Set the viewport and scissor to the [projected rectangle](../coordinates.md).
Skip an empty rectangle. Keep the original order of all other commands.

The fragment shader reads `FragCoord` with an upper-left origin.
It samples one combined image and sampler at set 0, binding 0. It writes color at location 0.
The [pipeline layout](textures.md) reserves 56 bytes of fragment push constants.
Each member is a pair of signed 32-bit integers.

| Byte offset | X and Y values |
| --- | --- |
| 0 | Drawable origin of grid pixel (0, 0) |
| 8 | Drawable pixels per world pixel, equal to scale times zoom |
| 16 | Camera origin minus destination origin |
| 24 | Full destination size in world pixels |
| 32 | Source origin in texels |
| 40 | Source size in texels |
| 48 | Full texture size in texels |

Truncate the positive fragment center to a drawable pixel. Subtract the grid origin.
Divide by the world pixel step and add the translation. This gives a local world pixel for each axis.
Select the texel at the center of that pixel.

```text
local  = (pixel - origin) div step + translation
sample = ((2 * local + 1) * sourceSize) div (2 * destinationSize)
texel  = sourceOrigin + sample
```

The local pixel is inside the original destination even after clipping.
The size limits keep the integer numerator below 2³¹.
The resulting texel stays within the selected atlas rectangle.
Normalize its center by the texture size and use [nearest filtering](https://docs.vulkan.org/spec/latest/chapters/samplers.html)
at mip level zero with clamp-to-edge addressing.

## Blend in linear light

Accept straight alpha in input textures and in the linear clear color.
Multiply the clear RGB values by the clear alpha before the render pass.
Decode sRGB texture samples to linear RGB. Keep alpha linear.
The destination holds premultiplied RGB and accumulated alpha.

```text
outRGB = sourceRGB * sourceAlpha + destinationRGB * (1 - sourceAlpha)
outA   = sourceAlpha             + destinationA   * (1 - sourceAlpha)
```

Use a blendable sRGB attachment with the sRGB nonlinear presentation color space.
The [framebuffer operations](https://docs.vulkan.org/spec/latest/chapters/framebuffer.html) decode the destination RGB before blending
and encode the result for storage. Reject unsupported formats and color spaces.
See [pixel comparisons](../testing.md) for the rounding limits.

## Source

- [Instruction shapes and interface checks](../../../../../src/fpas/std/graphics/vulkan/spirv.fpas)
- [Vertex and fragment instructions](../../../../../src/fpas/std/graphics/vulkan/shaders.fpas)
- [Shader module creation and release](../../../../../src/fpas/std/graphics/vulkan/modules.fpas)
- [Graphics pipeline and blend state](../../../../../src/fpas/std/graphics/vulkan/pipeline.fpas)
- [Command validation, clipping and draws](../../../../../src/fpas/std/graphics/vulkan/quads.fpas)
