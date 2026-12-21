# Draw ordered sprite batches

The [2D renderer](../../graphics.md#draw-a-frame) validates every command before acquiring a swapchain image.
It checks each texture ID against its renderer and generation, including IDs on clipped commands.
It can reuse the dimensions of an immediately repeated ID during validation.

## Preserve order

1. Subtract the pivot from the destination position. [Project and clip](../coordinates.md) the world rectangle.
   Skip an empty intersection.
2. Keep the next visible sprite in the active batch when its texture, blend mode and clip match and the batch has room.
   Compare the supplied grid clips. A missing clip and an explicit full-grid clip are different states.
3. Issue the previous draw before changing the pipeline or descriptor. Update the [fragment parameters](shaders.md#draw-a-sprite)
   when the texture changes. Keep the same bindings across a capacity split.
4. Write the visible instance at the next buffer position. Issue the last pending draw before the pass ends.

Never sort sprites by texture. Two translucent sprites can give different colors in opposite orders.
An atlas lets adjacent commands select different source rectangles with one binding.
The application chooses the frame, order and lifetime of the atlas.

## Buffer layout

The first nonempty frame allocates one host-visible buffer for `16 + 64 * MaxCommands` bytes.
The device can require more bytes. Check its allocation size and the FPAS instance size before writing.
The first 12 bytes hold the six `uint16` indices 0, 1, 2, 2, 1, 3. Four bytes of padding follow.
[Bind the index buffer](https://docs.vulkan.org/refpages/latest/refpages/source/vkCmdBindIndexBuffer.html) at offset zero.
[Binding 0](https://docs.vulkan.org/refpages/latest/refpages/source/VkVertexInputBindingDescription.html)
starts at byte 16, steps by 64 bytes and advances once per instance.

| Location | Offset in bytes | Format | Components |
| --- | --- | --- | --- |
| 0 | 0 | Four `float32` values | Left, top, width and height in clip space |
| 1 | 16 | Four `int32` values | Camera minus world origin, then full destination size |
| 2 | 32 | Four `int32` values | First sampled texel, then signed source size |
| 3 | 48 | Four `float32` values | Linear red, green, blue and opacity multipliers |

Set the viewport and scissor to the drawable grid area.
Use [`vkCmdDrawIndexed`](https://docs.vulkan.org/refpages/latest/refpages/source/vkCmdDrawIndexed.html)
with six indices, the number of visible sprites in the batch and the first instance in the buffer.
Use zero for the first index and vertex offset. Each instance draws two triangles.

With `BatchSize := 1`, set the viewport and scissor to each projected rectangle instead.
Use a full clip-space rectangle and one `vkCmdDraw` triangle strip with four vertices for each sprite.
The [pixel probe](../testing.md#compare-vulkan-pixels) compares this path with two indexed capacities and an FPAS rasterizer.

## Reuse the buffer

[Wait for the previous submission](submission.md) before mapping the buffer.
Write the indices on the first mapping. Write instances in order without wrapping at the batch limit.
[Flush noncoherent memory](textures.md) and unmap before submission.
Reuse the buffer and the two pipelines across size changes. Rebuild the pipelines if the attachment format changes.
Release the buffer after the last submission when the renderer closes.

## Source

- [Command validation, clipping and draws](../../../../../src/fpas/std/graphics/vulkan/quads.fpas)
- [Index prefix and instance attributes](../../../../../src/fpas/std/graphics/vulkan/instances.fpas)
