# Milestone 2. Portable 2D graphics

Build `Std.Graphics` over the [Vulkan presenter](milestone-1/vulkan.md).
Draw a small pixel art scene with a scrolling camera, overlapping transparent sprites and a pointer highlight.
The example uses the [window loop](milestone-1/window.md) and can run without audio or a game session.

## Public contract

| Input or operation | Ownership and result |
| --- | --- |
| `WithRenderer` | Borrow a window, select a render resolution and run an immediate body with a scoped renderer. |
| `Upload` | Validate width, height, row stride, color space and RGBA bytes. Return a texture ID for this renderer. |
| `Frame` | Describe a clear color, viewport, clip rectangles and ordered sprite draws with source and destination rectangles. |
| `Draw` | Consume the frame description. Return presentation status, actual viewport, draw count and uploaded bytes. |
| `ReleaseTexture` | Invalidate the ID immediately. Reclaim device memory after the last referencing submission completes. |

Validate generation and bounds before submitting a frame. Reject a texture from another renderer.
Limit texture dimensions, total bytes and commands before allocation. Include an error for an exhausted budget.
A lost device invalidates its IDs. Retain the application recipe or source pixels needed for a new upload.

## 2.1. Pixel coordinates

1. Define the origin at the top left. Use half-open rectangles and a single transform from render pixels to drawable pixels.
2. Start with a 640 × 360 grid. Choose the largest fitting integer scale and center it.
   At 1920 × 1080 use scale 3. At 1366 × 768 use scale 2, with offsets 43 and 24.
3. Below the base resolution, keep scale 1 and crop to the centered visible rectangle.
   Report the crop and allow the caller to choose a smaller grid explicitly. Never divide by zero.
4. Transform the camera once per frame. Snap shared tile edges in render space before scaling.
   Use [nearest sampling](https://docs.vulkan.org/spec/latest/chapters/samplers.html) and clamp atlas lookups to the selected rectangle.
5. Invert the last displayed transform for pointer selection. Return no hit in the margins.
   Test all four corners, odd margins, negative world positions, zoom changes and a resize between click and update.

## 2.2. First textured frame

Generate an asymmetric RGBA checkerboard in FPAS. Test channel order and orientation before reading any image files.
Use a small FPAS reference rasterizer in the tests for clipping, sampling and blending.

- Create a texture image, staging storage, sampler and view. Select supported memory types and obey alignment and noncoherent flush requirements.
  Track image transitions from upload to sampling. Reuse staging memory only after completion.
- Define one vertex shader and one fragment shader for textured quads.
  Construct their fixed [SPIR-V](https://registry.khronos.org/SPIR-V/specs/unified1/SPIRV.html) word streams in FPAS with named instructions and operands.
  Keep them internal. A general shader language and an external compiler are outside this milestone.
- Check instruction lengths, ID bounds, entry points, attribute locations and descriptor bindings.
  Verify [shader module requirements](https://docs.vulkan.org/refpages/latest/refpages/source/VkShaderModuleCreateInfo.html) before pipeline creation.
  Test the modules on both drivers and run validation where available.
- Accept straight alpha in assets. Decode sRGB colors to linear values before blending. Keep alpha linear.
  Use source-over blending with one documented alpha convention throughout the pipeline.
- Replace size-dependent attachments on a swapchain rebuild. Retain uploaded textures when the logical device survives.

## 2.3. Ordered sprites and assets

Store the source rectangle, pivot, destination, tint and flip flags as values.
The caller supplies draw order. Batch adjacent compatible draws using one indexed quad buffer.
Flush on texture, blend state, clip or capacity changes. Never reorder overlapping translucent sprites to improve a batch count.
Keep atlas storage separate from animation and game rules.

Add [PNG](https://www.w3.org/TR/png-3/) as a separate FPAS decoder after raw textures work.
Start with non-interlaced 8-bit RGB and RGBA. Validate chunk order, lengths, checksums and row filters.
Use bounded [zlib](https://www.rfc-editor.org/rfc/rfc1950.html) and [DEFLATE](https://www.rfc-editor.org/rfc/rfc1951.html) decoding.
Review the existing [gzip implementation](../../pascal/std/compress/gzip.md) for reusable private DEFLATE logic.
PNG uses a different wrapper. Reject unsupported variants explicitly.

## Acceptance

- Compare offscreen pixels with the reference for a transparent edge, a clipped sprite and two opposite draw orders.
  Compare opaque source colors exactly and document rounding tolerances for blended values.
- Scroll across a large tile boundary at integer scales 1 to 4. Check for seams, half-pixel drift and incorrect pointer selection.
- Draw 1, 1000 and 10000 visible sprites with one atlas, then alternating atlases.
  Record submitted geometry, actual draw calls, CPU frame time, presentation waits and peak storage separately.
- Force a tiny batch limit and verify the same pixels. Repeat upload, draw, release and resize with stale IDs.
- Run the example through the installed SDK. Feed the verified drawing contract into [milestone 4](engine.md).
