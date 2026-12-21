# Submit and retire a frame

The [presenter](../vulkan.md) uses one primary command buffer and at most one outstanding graphics submission.
The graphics fence protects the command pool and the acquire semaphore.
Each [swapchain image](swapchain.md) owns the semaphore that presentation waits on.

## Normal sequence

1. Defer work while hidden or during a pending display change. Check the geometry revision and update the swapchain when required.
2. Wait for a previous graphics submission. Acquire an image and check its index.
3. If this image has a pending presentation fence, wait for that fence before resetting it.
4. Reset the command pool. Record the clear in a render pass over the entire image.
   For [2D frames](../../graphics.md), record the visible [sprite batches](batches.md) in that pass.
5. Reset the graphics fence immediately before submission.
   Wait on the acquire semaphore at the color attachment output stage.
   Signal the image's completion semaphore. Mark the submission active only if it succeeded.
6. Call [`vkQueuePresentKHR`](https://docs.vulkan.org/refpages/latest/refpages/source/vkQueuePresentKHR.html)
   on the presentation queue. Record the result and any pending presentation fence.

Each acquisition or fence wait in this path has an eight-millisecond timeout.
A timeout returns control to the caller. If the presenter already acquired an image, it retains the image for the next call.
A caller can process input between attempts.
The 2D renderer validates commands before acquisition.
It returns a new [viewport](../coordinates.md) only after an accepted presentation with the current geometry.
It counts the uploaded bytes once per submission, including a pass that only clears the target.
`WaitNanoseconds` includes the previous submission fence and image acquisition, the image retirement wait and the queue present call.
It excludes swapchain replacement and time in the application event loop.
A missing monotonic clock sample contributes zero. See the [benchmark](../benchmark.md).

## Unexpected results

- Acquisition timeout or not ready returns `Deferred`. No submission fence reset occurs.
- Out of date returns `Rebuild`. A presentation failure after submission can still have a queued semaphore wait.
- A suboptimal acquisition still supplies an image. Present it and check the surface on the next attempt.
- On surface loss during `PresentClear`, the presenter tries to recreate the surface and select a device again.
  Another loss before successful presentation ends recovery.
- A 2D draw failure stops the renderer when Vulkan reports an error. Return from the renderer scope.
  Open a new scope and [upload the textures](textures.md) again if the window is usable.
- On device loss, stop submitting and skip waits on the lost device.
  Return the error to the owner.

## Retirement

Replacement and teardown can block longer than a frame attempt.
The presenter waits for device idle and any pending presentation fences before releasing the swapchain resources.
It enables [KHR](https://docs.vulkan.org/refpages/latest/refpages/source/VK_KHR_swapchain_maintenance1.html)
or [EXT](https://docs.vulkan.org/refpages/latest/refpages/source/VK_EXT_swapchain_maintenance1.html)
maintenance support when available.
Without those fences, device idle alone cannot prove that the presentation engine has released every reference.
See the [Vulkan semaphore lifetime guidance](https://docs.vulkan.org/guide/latest/swapchain_semaphore_reuse.html).

Release image resources before the render pass and swapchain.
Release the command resources and logical device before the surface and instance.
The window and system loader outlive the Vulkan objects.

## Source

- [Resource creation, waits and release](../../../../../src/fpas/std/graphics/vulkan/resources.fpas)
- [Command recording and graphics submission](../../../../../src/fpas/std/graphics/vulkan/commands.fpas)
- [Acquisition and presentation](../../../../../src/fpas/std/graphics/vulkan/frames.fpas)
- [2D recording, viewport and submission report](../../../../../src/fpas/std/graphics/vulkan/drawing.fpas)
