# Milestone 2. Portable 2D graphics

[`Std.Graphics`](../../pascal/std/graphics.md) implements steps 2.1 and 2.2 over the [Vulkan presenter](milestone-1/vulkan.md).
The [pixel art example](../../pascal/std/graphics/texture.md) scrolls a scene, zooms at the pointer and highlights tiles.
It uses the [window loop](milestone-1/window.md) without audio or a game session.
Step 2.3 remains open.

## Public contract

| Input or operation | Ownership and result |
| --- | --- |
| `WithRenderer` | Borrow a window, select a render resolution and run an immediate body with a scoped renderer. |
| `Upload` | Validate width, height, row stride, color space and RGBA bytes. Return a texture ID for this renderer. |
| `Frame` | Supply the window revision, clear color, camera and ordered quads with source, destination and optional clip rectangles. |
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

Keep the current one-draw-per-quad path as a reference for the batching checks.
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

## Verification

Use the [2D checks](../../pascal/std/graphics/testing.md) and the [interactive controls](../../pascal/std/graphics/texture.md).
The following results cover steps 2.1 and 2.2 in the working tree based on `42ab8598c`.

| Target and check | Expected result | Observed result |
| --- | --- | --- |
| Windows x86-64 and Linux x86-64 in WSL, portable tests | Exact bounds, shared edges, correct pointer selection and rejected invalid input | All ten tests passed. |
| Win32, Wayland and X11, offscreen Vulkan probe | Match the FPAS rasterizer at scales 1 to 4, including clipped and overlapping quads | All 31 comparisons passed on each backend. Linux used Mesa llvmpipe. |
| Win32, Wayland and X11, `texture.fpas --fullscreen` lifetime probe | Draw after a borderless change and restore without uploading again. Reject stale and foreign IDs. | Both transition frames used one draw and zero upload bytes. All three probes passed. |
| X11 on a virtual display, interactive example | Preserve a pinned tile after zoom and resize. Reject margin hits. Pick within a centered crop. | Tile (320, 160) stayed pinned at 1366 × 768. A margin click cleared it. At 317 × 501, (1, 71) selected the tile at (160, 0). |
| Separate SDK copies on Windows and Linux, `fpas run texture.fpas -- --once` | Build and present with only the example source, compiler, standard library, runtime and system services. | Both runs presented one quad and reported 461824 bytes. The SDK copies contained no CUI library. |

No Vulkan validation layer was available for these runs.
Linux hardware drivers and the [remaining display checks](milestone-1/verification.md#current-evidence) need separate coverage.
Batch limits, sprite throughput, image decoding and the engine integration belong to later steps.
