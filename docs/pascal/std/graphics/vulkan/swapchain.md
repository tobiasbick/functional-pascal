# Choose and replace a swapchain

The [presenter](../vulkan.md) checks surface capabilities before a build.
It retries incomplete count and fill queries within a fixed limit.
An empty list of formats or a missing color attachment usage prevents presentation.

## Selection

| Property | Rule |
| --- | --- |
| Extent | Use a fixed surface dimension when specified. Otherwise clamp the drawable pixels to the advertised range. Suspend at zero size. |
| Format | Prefer an 8-bit BGRA or RGBA sRGB format with the sRGB nonlinear color space. Accept the supported normalized alternatives. |
| Image count | Request one more than the minimum within the nonzero maximum. A maximum of zero imposes no upper bound. |
| Composite alpha | Prefer opaque. Select another supported flag if necessary. |
| Transform | Use the current surface transform. |
| Present mode | Require FIFO by default. Allow immediate presentation only when available. |
| Queue access | Use exclusive access for one family and concurrent access for a split pair. |

Read the images after creation. Allocate an image view, a framebuffer and a completion semaphore for each returned image.
Add a presentation fence for each image when the device supports the feature.
The render pass clears one color attachment and leaves it ready for presentation.
A clear requires no shaders or graphics pipeline.
The [2D pipeline](shaders.md) requires a blendable sRGB attachment with the sRGB nonlinear color space.
It rejects a normalized linear fallback. It can reuse a compatible pipeline and the same [textures](textures.md) after a resize.

## Replacement

A new window revision, an out-of-date result or a policy change can require a replacement.
A suboptimal result schedules a capability check. An unchanged choice can keep the current generation.

Before replacement, [retire the previous work](submission.md#retirement).
Release dependent resources and supply the previous swapchain to the creation call.
Never acquire another image from that handle after the call, including after failure.
Release a partial build on error. Increment `Info.Generation` only after a complete build.
Use `Info.ImageCount` to inspect the actual allocation.

## Source

- [Queue families, extent, count and alpha](../../../../../src/fpas/std/graphics/vulkan/policy.fpas)
- [Surface queries and format selection](../../../../../src/fpas/std/graphics/vulkan/surface.fpas)
- [Color attachment and render pass](../../../../../src/fpas/std/graphics/vulkan/renderpass.fpas)
- [Image resources, replacement and teardown](../../../../../src/fpas/std/graphics/vulkan/swapchain.fpas)
