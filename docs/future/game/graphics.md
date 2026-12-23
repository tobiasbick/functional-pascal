# Milestone 2. Portable 2D graphics

[`Std.Graphics`](../../pascal/std/graphics.md) implements steps 2.1 through 2.3 over the [Vulkan presenter](milestone-1/vulkan.md).
The [pixel art example](../../pascal/std/graphics/texture.md) scrolls a scene, zooms at the pointer and highlights tiles.
It uses the [window loop](milestone-1/window.md) without audio or a game session.
[Sunset Harbor](../../pascal/std/graphics/harbor.md) uses [`Std.Graphics.Png`](../../pascal/std/graphics/png.md) and ordered sprites.

## Public contract

| Input or operation | Ownership and result |
| --- | --- |
| `WithRenderer` | Borrow a window, select a render resolution and run an immediate body with a scoped renderer. |
| `Upload` | Validate width, height, row stride, color space and RGBA bytes. Return a texture ID for this renderer. |
| `Png.Decode` | Check the encoded file and return a bounded straight-alpha sRGB image without a device. |
| `Frame` | Supply the window revision, clear color, camera and ordered sprites with atlas rectangles, pivots, tint, sampling direction, blend mode and clip. |
| `Draw` | Consume the frame description. Return presentation status, actual viewport, visible instances, calls, buffer use, upload bytes and wait time. |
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

Each [quad](../../pascal/std/graphics.md#draw-a-frame) places a pivot in world space.
The two flip flags reverse sampling inside the selected atlas region. The tint multiplies straight linear RGBA.
The application owns the atlas layout and animation. It supplies draw order.

The [renderer](../../pascal/std/graphics/vulkan/batches.md) combines adjacent visible sprites in one indexed draw.
It splits a run at a different texture, blend mode or the configured capacity. Each instance has its own clipped bounds.
It never sorts overlapping sprites. A batch size of one selects the individual strip path.

The separate [PNG decoder](../../pascal/std/graphics/png.md) accepts every static PNG color type and depth with or without Adam7.
It checks chunk order, lengths, checksums and row filters. Its bounded zlib wrapper shares the
[private DEFLATE decoder](../../pascal/std/compress/deflate.md) with gzip. Unsupported formats fail explicitly.
The [image format plan](image-formats.md) records the PNG checks and schedules JPEG and WebP in the
[shared delivery order](README.md#image-and-audio-formats).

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
See [PNG verification](image-formats.md#png-verification) for the static decoder and the current atlas draw counts.
The checks for step 2.3 used the working tree based on `4ecb32c20`.
Windows x86-64 used the native Win32 Vulkan driver. Linux x86-64 used WSL and Mesa llvmpipe.
The pointer check below uses the step 2.2 baseline `42ab8598c`.

| Target and check | Expected result | Observed result |
| --- | --- | --- |
| Windows x86-64 and Linux x86-64 in WSL, portable tests | Exact bounds, shared edges, correct pointer selection and rejected invalid input | All 16 graphics tests and all nine gzip tests passed. |
| Win32, Wayland and X11, offscreen Vulkan probe | Match the FPAS rasterizer at scales 1 to 4, including clipped and overlapping quads | All 189 comparisons passed per backend. The two indexed capacities reproduced every reference strip byte. |
| Win32, Wayland and X11, `texture.fpas --fullscreen` lifetime probe | Draw after a borderless change and restore without uploading again. Reject stale and foreign IDs. | Four round trips passed per backend. Each transition used one draw for two visible sprites with zero upload bytes. |
| X11 on a virtual display, interactive example | Preserve a pinned tile after zoom and resize. Reject margin hits. Pick within a centered crop. | Tile (320, 160) stayed pinned at 1366 × 768. A margin click cleared it. At 317 × 501, (1, 71) selected the tile at (160, 0). |
| Separate SDK copies on Windows and Linux, `fpas run texture.fpas -- --once` | Build and present with only the example source, compiler, standard library, runtime and system services. | Both runs presented one quad and reported 461824 bytes. The SDK copies contained no CUI library. |
| Separate SDK copies on Win32, Wayland and X11, `fpas run harbor.fpas -- --once` | Decode the original 256 × 180 atlas and present the full scene. | All three runs showed 503 sprites, four draws and 184320 uploaded bytes. |
| X11 on a virtual display, `harbor.fpas` | Move left and switch off the beacon. | The boat and reflection moved and flipped together. The count changed to 501 sprites and three draws. |

No Vulkan validation layer was available for these runs.
The [Linux VM tests](milestone-1/verification.md#linux-vm) checked colors, focus and scale changes with software Vulkan.
The [game host plan](engine.md#43-presentation) uses this contract for frame selection, ground contacts, ordering and redraws.

## Sprite measurements

Use the [release benchmark and measurement procedure](../../pascal/std/graphics/benchmark.md).
Each process requests FIFO, warms up for 8 presentations and measures 61 more.
Use `--alternating` to change atlas at every sprite and `--reference` for an individual strip per sprite.
Each row kept the full 400 × 400 grid visible. All submitted counts matched the expected values.

| Sprites | Triangles | Instance bytes | Peak geometry allocation in bytes | One atlas, indexed calls | Alternating, indexed calls |
| ---: | ---: | ---: | ---: | ---: | ---: |
| 1 | 2 | 64 | 80 | 1 | 1 |
| 1000 | 2000 | 64000 | 64016 | 1 | 1000 |
| 10000 | 20000 | 640000 | 640016 | 1 | 10000 |

The buffer includes the 16-byte index prefix. The 10000-sprite reference used 10000 calls and the same allocation.
Both atlases were resident before measurement. No measured frame uploaded a texture.

The CPU column is the mean rendering thread time per presented frame.
Work and wait are separate medians in milliseconds. Work excludes the acquisition, wait and presentation intervals in `G.Draw`.
The thread can do CPU work during those intervals. Do not add thread time to either median.
The process peak includes the runtime and driver. Results apply only to these runs.

| Desktop | Sprites | Sequence | CPU ms | Work ms | Wait ms | Peak resident bytes |
| --- | ---: | --- | ---: | ---: | ---: | ---: |
| Win32 | 1 | One atlas | 0.512 | 0.427 | 16.136 | 173809664 |
| Win32 | 1 | Alternating | 0.768 | 0.390 | 16.261 | 173793280 |
| Win32 | 1000 | One atlas | 1.793 | 1.541 | 15.250 | 174563328 |
| Win32 | 1000 | Alternating | 3.842 | 3.122 | 13.570 | 175484928 |
| Win32 | 10000 | One atlas | 9.221 | 8.548 | 7.736 | 181592064 |
| Win32 | 10000 | Alternating | 20.492 | 20.807 | 0.297 | 184729600 |
| Win32 | 10000 | Reference | 22.285 | 21.095 | 2.281 | 184610816 |
| Wayland | 1 | One atlas | 0.565 | 0.276 | 15.921 | 92549120 |
| Wayland | 1 | Alternating | 0.485 | 0.248 | 15.943 | 91762688 |
| Wayland | 1000 | One atlas | 1.625 | 1.292 | 14.880 | 93261824 |
| Wayland | 1000 | Alternating | 2.742 | 2.352 | 13.867 | 134156288 |
| Wayland | 10000 | One atlas | 9.200 | 8.892 | 7.376 | 107560960 |
| Wayland | 10000 | Alternating | 21.221 | 20.893 | 65.649 | 163028992 |
| Wayland | 10000 | Reference | 20.394 | 19.995 | 13.838 | 112963584 |
| X11 | 1 | One atlas | 0.265 | 0.101 | 2.059 | 92282880 |
| X11 | 1 | Alternating | 0.247 | 0.092 | 2.063 | 92139520 |
| X11 | 1000 | One atlas | 1.055 | 0.926 | 1.967 | 93913088 |
| X11 | 1000 | Alternating | 2.315 | 2.128 | 4.454 | 134885376 |
| X11 | 10000 | One atlas | 9.370 | 8.970 | 4.695 | 107880448 |
| X11 | 10000 | Alternating | 20.942 | 20.576 | 65.648 | 163831808 |
| X11 | 10000 | Reference | 19.907 | 19.609 | 13.353 | 114032640 |

On all three desktops, one atlas reduced the 10000-sprite work interval to less than half the reference value.
Alternating atlases prevented grouping. Keep art that often appears together in one atlas when the texture budget permits.
Preserve drawing order even when that requires more calls.
