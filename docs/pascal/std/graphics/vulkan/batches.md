# Draw ordered triangle and sprite batches

The [2D renderer](../../graphics.md#draw-a-frame) validates every command before acquiring a swapchain image.
It checks each texture ID against its renderer and generation, including IDs on clipped commands.
It can reuse the dimensions and shader of an immediately repeated ID during validation.
Check the shader on every command. Report whether the frame needs distance pipelines.

## Triangle lists

Draw triangles in submission order before the sprites.
Write three 80-byte vertices per triangle to a dedicated buffer.
Use six attributes with `float32` components.

| Location | Byte offset | Components |
| --- | --- | --- |
| 0 | 0 | Projected position |
| 1 | 8 | Texture coordinates |
| 2 | 16 | Linear color and alpha |
| 3 | 32 | Sheen, roughness, metallic fraction and relief |
| 4 | 48 | Two wave phases, lateral ray origin and signed depth |
| 5 | 64 | Two texture spans, aspect ratio and waterline |
Use one `vkCmdDraw` for each uninterrupted run of the same texture.
Check the entire vertex count against the `uint32` range before calculating byte lengths or converting draw arguments.

## Preserve order

1. Subtract the pivot from the destination position. [Project and clip](../coordinates.md) the world rectangle.
   Skip an empty intersection.
2. Keep the next visible sprite in the batch if its texture, shader and blend mode match and the batch has room.
   Store the clipped rectangle in each instance. Different clips can share a draw.
3. Issue the previous draw before changing the pipeline or descriptor. Update the [fragment parameters](shaders.md#draw-a-sprite)
   when the texture changes. Keep the same bindings across a capacity split.
   In `Fit`, select integer coordinates for nearest sampling and fractional coordinates for linear sampling.
   In `Cover`, keep fractional coordinates for both filters.
4. Write the visible instance at the next buffer position. Issue the last pending draw before the pass ends.

Never sort sprites by texture. Two translucent sprites can give different colors in opposite orders.
An atlas lets adjacent commands select different source rectangles with one binding.
The application chooses the frame, order and lifetime of the atlas.

## Buffer layout

The first nonempty sprite list requests a host-visible buffer of `16 + 80 * Quads.Length()` bytes.
The device can require more bytes. Check its allocation size and the FPAS instance size before writing.
The first 12 bytes hold the six `uint16` indices 0, 1, 2, 2, 1, 3. Four bytes of padding follow.
[Bind the index buffer](https://docs.vulkan.org/refpages/latest/refpages/source/vkCmdBindIndexBuffer.html) at offset zero.
[Binding 0](https://docs.vulkan.org/refpages/latest/refpages/source/VkVertexInputBindingDescription.html)
starts at byte 16, steps by 80 bytes and advances once per instance.

| Location | Offset in bytes | Format | Components |
| --- | --- | --- | --- |
| 0 | 0 | Four `float32` values | Left, top, width and height in clip space |
| 1 | 16 | Four `int32` values | Camera minus world origin, then full destination size |
| 2 | 32 | Four `int32` values | Source origin, then signed source size |
| 3 | 48 | Four `float32` values | Linear red, green, blue and opacity multipliers |
| 4 | 64 | Four `float32` values | Wind offset in normalized device coordinates and world pixels, then two padding values |

Set the viewport and scissor to the drawable grid area.
Use [`vkCmdDrawIndexed`](https://docs.vulkan.org/refpages/latest/refpages/source/vkCmdDrawIndexed.html)
with six indices, the number of visible sprites in the batch and the first instance in the buffer.
Use zero for the first index and vertex offset. Each instance draws two triangles.

With `BatchSize := 1`, set the viewport and scissor to each projected rectangle instead.
Use a full clip-space rectangle and one `vkCmdDraw` triangle strip with four vertices for each sprite.
The [pixel probe](../testing.md#compare-vulkan-pixels) compares this path with two indexed capacities and an FPAS rasterizer.

## Reuse the buffer

[Wait for the previous submission](submission.md) before mapping the buffer.
Track the requested capacity of each mesh, sprite and UI buffer separately from device padding.
Reuse a buffer until the requested bytes exceed its capacity.
On growth, request twice the capacity or the required size, whichever is larger.
If memory cannot hold the extra capacity, retry with the required size.
Release partial allocations before a retry or error return.
Write the indices on the first mapping. Write instances in order without wrapping at the batch limit.
[Flush noncoherent memory](textures.md) and unmap before submission.
Reuse the buffer and pipelines across size changes. Each coordinate mode has a source-over and an additive pipeline.
Create a separate pair for [distance coverage](shaders.md#reconstruct-distance-coverage) on the first frame that needs it.
Release all pairs if the attachment format changes. Build the distance pair again on demand.
Release the buffer after the last submission when the renderer closes.

## Source

- [Offscreen target and readback](../../../../../src/fpas/std/graphics/vulkan/offscreen.fpas)
- [Command validation, clipping and draws](../../../../../src/fpas/std/graphics/vulkan/quads.fpas)
- [Triangle validation and draws](../../../../../src/fpas/std/graphics/vulkan/mesh.fpas)
- [Index prefix and instance attributes](../../../../../src/fpas/std/graphics/vulkan/instances.fpas)
