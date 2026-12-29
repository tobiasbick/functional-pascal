# Vulkan texture storage

The [2D renderer](../../graphics.md) owns textures for the lifetime of one [presentation scope](setup.md).
A texture ID contains the window ID, presentation number, slot and upload generation.
Check the first two values before indexing the slot table. A live slot must have a matching nonzero generation.

## Choose a sampler

The renderer creates two [samplers](https://docs.vulkan.org/refpages/latest/refpages/source/VkSamplerCreateInfo.html).
Both use normalized coordinates and clamp-to-edge addressing. The linear sampler interpolates between mip levels.
One uses nearest filtering for both magnification and minification. The other uses linear filtering for both.
The [upload call](../../graphics.md#supply-pixels) selects the sampler independently of the RGB encoding for color images.
Distance fields require linear encoding and filtering. Reject a mismatch before waiting, allocating or charging the upload budget.

## Create an upload

Validate the image and the renderer limits before device allocation.
Wait for the previous graphics submission before reusing the command pool.
Collect retired textures and check the remaining byte and slot budgets.
The byte budget counts unpadded RGBA rows across all levels.

1. Query format and usage support for an optimal 2D image with the requested mip levels, one layer and one sample.
   Use `R8G8B8A8_SRGB` for sRGB input and `R8G8B8A8_UNORM` for linear input.
   For linear sampling, check the [optimal tiling features](https://docs.vulkan.org/refpages/latest/refpages/source/VkFormatFeatureFlagBits.html)
   for sampled images and linear filtering. Report `Unsupported('linear texture filtering')` if either feature is missing.
2. Allocate the size from the device memory requirements. Bind the image at offset zero in its own allocation.
   Check the heap index and size against the [allocation requirements](https://docs.vulkan.org/refpages/latest/refpages/source/vkAllocateMemory.html).
   Exclude tile heaps and memory types that require lazy allocation, [protected images](https://docs.vulkan.org/refpages/latest/refpages/source/vkBindImageMemory.html)
   or the AMD device-coherent feature. Prefer device-local memory. Create a color image view.
3. Create a transfer source buffer in host-visible memory. Prefer coherent memory for uploads and cached host memory for readback buffers.
   Device-local storage and storage-vertex buffers prefer device-local memory.
   Map the full allocation and copy each RGBA row without padding.
4. For noncoherent memory, flush the [mapped range](https://docs.vulkan.org/refpages/latest/refpages/source/VkMappedMemoryRange.html)
   before unmapping. Use offset zero and `VK_WHOLE_SIZE` to include the final partial atom.
   For a readback buffer, invalidate the same range before reading.
5. On the graphics queue, change the layout from undefined to transfer destination.
   Copy the buffer into level zero. For each additional level, transition the previous level to a transfer source and blit with linear filtering.
   Transition all levels to shader read-only before sampling.
6. Submit with a fence. Wait for completion before releasing the staging buffer and its memory.
   Write the image view and selected sampler into the slot's combined descriptor on every upload.
   Record the filter for [sprite coordinates](shaders.md#draw-a-sprite) and the shader for command validation.
   Publish the ID after success. Clear both settings when the slot becomes free.

Each upload completes synchronously. Load reusable textures before the frame loop.
A failed upload releases the partial allocation. A lost device ends the renderer session.

## Retire a texture

`ReleaseTexture` sets the slot generation to zero. A second release and any subsequent draw with that ID fail.
If the last submission is pending, retain the allocation and charge its bytes until the fence signals.
A draw can collect retired slots after acquisition. A new upload can also wait and collect them.
Destroy the view and image before freeing the memory. Reuse the slot's descriptor only after retirement.

The descriptor pool, samplers, [pipeline layout](shaders.md) and [geometry buffer](batches.md) belong to the renderer.
They survive a change of window size. A [swapchain replacement](swapchain.md) has its own image views and framebuffers.
At scope exit, wait for the device unless it is lost. Release the buffer, pipelines, descriptor pool, layouts, samplers and texture table
before closing the presentation scope. If setup fails, release only the handles that setup created.

For UI and particle images, the renderer copies the mapped bytes directly into the returned array.
It releases the mapping on success and after an invalidation error.

## UI texture table

The [UI texture table](../vulkan.md#present-a-ui-draw-list) allocates a linear clamp-to-edge sampler, a 256-slot descriptor pool and a 1x1 black fallback image in slot 0.
It uploads `R8_UNORM` glyph atlases and `R8G8B8A8_UNORM` user images, including partial sub-rectangle updates with a caller source stride.
Sprites and the UI share the sampler, descriptor and upload code. Each renderer owns its descriptor pool and pipeline layout.
For a partial update, start with the shader read-only layout to preserve pixels outside the rectangle.
Destroyed textures stay alive while GPU work is in flight or while `SetHoldDeferred` retains a deferred draw list for retry.

## Source

- [UI texture table, partial uploads and deferred retirement](../../../../../src/fpas/std/graphics/vulkan/ui/textures.fpas)

- [Renderer storage and texture slots](../../../../../src/fpas/std/graphics/vulkan/canvas.fpas)
- [Memory type selection and dedicated allocation](../../../../../src/fpas/std/graphics/vulkan/memory.fpas)
- [Map, flush and invalidate](../../../../../src/fpas/std/graphics/vulkan/mapping.fpas)
- [Image properties and views](../../../../../src/fpas/std/graphics/vulkan/images.fpas)
- [Staging and layout transitions](../../../../../src/fpas/std/graphics/vulkan/transfers.fpas)
- [Shared sampler and descriptor setup](../../../../../src/fpas/std/graphics/vulkan/samplers.fpas)
- [Sprite descriptors and renderer cleanup](../../../../../src/fpas/std/graphics/vulkan/descriptors.fpas)
- [Upload, validation and retirement](../../../../../src/fpas/std/graphics/vulkan/textures.fpas)
