# Vulkan presentation

[Steps 1.3 to 1.5](README.md#implementation-sequence) introduce `Std.Graphics.Vulkan`.
Present one color through Vulkan. No graphics pipeline, shader compiler or asset loader is needed for this step.

## Public lifetime

Use [`WithPresentation(Owner, Settings, Body)`](../../../pascal/std/graphics/vulkan.md).
The call borrows the window and runs an immediate FPAS body on the window thread.
The body drives the event loop. It borrows the presenter for the duration of the call.
The presenter owns the surface, device, swapchain and synchronization objects. It releases them before returning.
Keep the window alive through surface destruction. No driver object can escape through the result.

| Operation | Contract |
| --- | --- |
| `Inspect` | Return the selected device, API version, surface kind, format, pixel extent, present mode and enabled features. |
| `PresentClear` | Accept a confirmed geometry revision and finite RGBA values in the range 0 to 1. Report presented, deferred, or rebuild required. |
| `RequestVSync` | Request a policy. Confirm the effective mode after a successful swapchain change. |

Use `VulkanError` for setup and terminal failures. Include the failing operation and native result when available.
Distinguish a missing loader, an unavailable extension, no presentable device, surface loss and device loss.
Never silently select a CUI or software window renderer. Report a Vulkan CPU device explicitly.

## Select a device

1. Load `vulkan-1.dll` or `libvulkan.so.1` on demand. Check the [loader interface](https://github.com/KhronosGroup/Vulkan-Loader/blob/main/docs/LoaderApplicationInterface.md).
   Resolve global and instance commands with [vkGetInstanceProcAddr](https://docs.vulkan.org/refpages/latest/refpages/source/vkGetInstanceProcAddr.html).
   Resolve device commands with [vkGetDeviceProcAddr](https://docs.vulkan.org/refpages/latest/refpages/source/vkGetDeviceProcAddr.html).
   Keep addresses within the lifetime of the loader and dispatch object.
2. Declare the required [function pointers](../../../pascal/language/functions/c-imports.md#function-pointers) in private FPAS binding units.
   Verify the x64 ABI for handles, `VkBool32`, flags, counts, unions and pointer fields.
   Initialize structure tags and extension chains. Keep pointed-to storage live until the native call returns.
3. Negotiate the instance version. Start with the Vulkan 1.0 render pass and submission operations.
   Query extensions and their dependencies before enabling them.
   Repeat count and fill queries on `VK_INCOMPLETE` with checked sizes and a bounded retry count.
4. Enable `VK_KHR_surface` and exactly the [window system extension](https://docs.vulkan.org/guide/latest/wsi.html) for the actual connection.
   Create the instance, then the surface from the borrowed Win32, XCB or Wayland description.
5. For each physical device check `VK_KHR_swapchain`, graphics queues, presentation support **for this surface**, formats and present modes.
   Record the reason for each rejected device. Prefer one family that supports both operations.
6. If the families differ, create both queues and use concurrent sharing for their distinct family indices.
   With one family use exclusive sharing. Use a deterministic tie break and report the selected queues.
7. Create the logical device, resolve commands and allocate one frame's command pool, command buffer, acquire semaphore and initially signaled submission fence.
   Test each partial acquisition with a forced failure and reverse cleanup.

## Select a swapchain

Read the [surface capabilities](https://docs.vulkan.org/refpages/latest/refpages/source/VkSurfaceCapabilitiesKHR.html), format pairs and [present modes](https://docs.vulkan.org/refpages/latest/refpages/source/VkPresentModeKHR.html) on each rebuild.

- Defer work for a zero drawable dimension. Use a fixed surface extent when supplied.
  Otherwise clamp drawable pixels to the advertised range. Do not use the logical client size.
- Prefer an sRGB color format with its advertised color space. Handle the undefined-format choice explicitly.
  Require color attachment support. Select a supported composite alpha mode and surface transform.
- Request one more than the minimum image count if possible. A maximum of zero means no advertised upper bound.
  Allocate per-image state from the actual returned count.
- Use FIFO for VSync. For a request to allow tearing, select immediate mode only when available.
  Otherwise report the unsupported setting and retain the confirmed policy. Do not label mailbox mode as tearing.
- Build a view and framebuffer per image. Keep format-dependent render pass objects with their generation.
  Allocate one render-finished semaphore per image. The swapchain owns its images.

## Present a color

1. Wait for the previous submission fence in bounded intervals while a frame is due. Keep close requests responsive.
2. [Acquire](https://docs.vulkan.org/refpages/latest/refpages/source/vkAcquireNextImageKHR.html) with a finite timeout.
   On timeout or `VK_NOT_READY` return control to the event loop with a retry deadline.
   On `VK_ERROR_OUT_OF_DATE_KHR` request a rebuild. Leave the submission fence signaled on these paths.
3. After successful acquisition, validate the index. Finish a suboptimal acquisition and schedule a rebuild.
   If a resize or close arrives now, settle the acquired image and semaphore before retiring this generation.
4. Record one full-area render pass with [load operation clear](https://docs.vulkan.org/refpages/latest/refpages/source/VkAttachmentLoadOp.html) and store the result.
   Discard the previous contents. Transition from undefined to color attachment and finish in the presentation layout.
   Synchronize the first attachment access with the acquire wait at color attachment output.
5. Reset the submission fence only when ready to submit. Submit once, wait on the acquire semaphore and signal the image's render-finished semaphore.
   A failed submit must not lead to another wait on the reset fence.
6. [Present](https://docs.vulkan.org/refpages/latest/refpages/source/vkQueuePresentKHR.html) that image with the matching wait semaphore.
   Count successful and suboptimal presentations separately. Return control without an idle wait after every frame.
   A successful queue operation alone cannot prove the screen displayed the requested color.

## Rebuild and release

| Condition | Required action |
| --- | --- |
| Resize, scale, monitor or VSync change | Combine changes. Requery capabilities for the latest confirmed size. |
| Minimized or zero extent | Stop acquiring. Wait for window events. Rebuild once drawable again. |
| Out of date | Stop acquiring from this generation. Resolve pending work and rebuild. |
| Suboptimal | Present the acquired image. Recheck the surface. Avoid a continuous rebuild if the supported choices are unchanged. |
| Surface lost | Retire the swapchain and surface. Try one fresh surface for a live window and repeat presentation support checks. |
| Device lost or repeated recovery failure | Stop submissions. Return the failure to the application. Do not wait indefinitely for completion. |

Keep a generation number on images, commands and framebuffers.
Passing [`oldSwapchain`](https://docs.vulkan.org/refpages/latest/refpages/source/VkSwapchainCreateInfoKHR.html) retires the old handle even if creation fails.
Never resume acquisition on it. Clean up the partial replacement before another attempt.

Follow the [semaphore reuse rules](https://docs.vulkan.org/guide/latest/swapchain_semaphore_reuse.html).
A graphics fence only covers submission. Reuse an image's presentation semaphore after reacquiring that image and waiting for acquisition.
Track enqueued presentation waits even when presentation returns out of date.

Prefer [KHR presentation fences](https://docs.vulkan.org/refpages/latest/refpages/source/VK_KHR_swapchain_maintenance1.html) or the supported [EXT form](https://docs.vulkan.org/refpages/latest/refpages/source/VK_EXT_swapchain_maintenance1.html).
Enable the feature and all prerequisites. Wait only for fences attached to enqueued operations.
Without this feature, use a conservative device idle wait on replacement and shutdown.
Record the [remaining lifetime limitation](https://docs.vulkan.org/guide/latest/swapchain_semaphore_reuse.html) for that path.
An idle wait alone cannot prove that the presentation engine released every reference.

Release dependent framebuffers before views, then retire synchronization objects and the swapchain.
Release command storage and the device before the surface, instance and loader.
Keep processing required native messages on the owner. Verify every exit against the [failure matrix](verification.md).
