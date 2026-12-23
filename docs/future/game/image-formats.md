# Image decoders for games

Follow the [image and audio format order](README.md#image-and-audio-formats).
The SDK reads [static PNG images](../../pascal/std/graphics/png.md). JPEG and WebP are planned.
The following steps cover still images. Encoding and animation are outside this plan.

## 1. PNG

[`Std.Graphics.Png`](../../pascal/std/graphics/png.md#choose-a-static-png) returns straight-alpha RGBA8 for all 15 color and depth combinations.
It compares transparency keys before scaling and resets row history at each nonempty Adam7 pass.
The [portable tests](../../pascal/std/graphics/png.md#source) use an independent eight-by-eight pattern to select pass pixels.
They compare each profile at 1 × 1, 1 × 9, 9 × 1 and 13 × 11 in both scan orders.
Separate cases check partial alpha tables, packed padding, invalid indices, truncated passes, bad filters and excess expanded data.

### PNG verification

The checks used the working tree based on `5e67766f6` on Windows x86-64 and Linux x86-64 under WSL 2.
Both SDK builds checked all 56 projects. Both platforms passed seven CTests.
Windows passed all 3054 workspace tests. WSL passed 3053 tests on the first run.
The remaining 47 required the C test libraries. After building those libraries, all 47 passed.
The full native project then passed all 961 tests in WSL.

Each system passed 22 portable graphics tests and nine native graphics tests in development and release modes.
The [Vulkan probe](../../pascal/std/graphics/testing.md#compare-vulkan-pixels) passed all 378 comparisons per run.
It compared direct RGBA uploads with an indexed Adam7 atlas. Separate Wayland and X11 runs passed with Mesa Lavapipe in WSL.

An additional release check compared 12150 images on each system.
It combined widths and heights from 1 through 9 with all 15 profiles, both scan orders and all five filters.
For 16-bit samples, it varied the low bits within the rounding interval of each reference byte.
Every decoded image matched its reference pixels.
Both systems also reproduced all 65536 gray levels after rounding. Only the exact 16-bit transparency key produced alpha zero.
Adam7 RGBA16 images of 16384 × 1 and 1 × 16384 pixels passed with a 65536-byte output limit.
Reducing the limit by one byte returned `LimitExceeded` in both cases.

The installed SDK built a separate copy of [Sunset Harbor](../../pascal/std/graphics/harbor.md).
The original RGBA8 atlas and an Adam7 RGBA16 copy decoded to the same 184320 bytes.
Both files produced 503 visible sprites and two draws with `--once` on Win32, Wayland and X11.

An independent check used FFmpeg 8.0.1 to encode 513 × 511 test patterns with mixed filters and export reference pixels.
The SDK has no FFmpeg dependency. Both systems matched every output byte for all nine files.
The reference used RGBA8 for lower depths and big-endian RGBA16 for 16-bit samples.
The comparison rounded the latter to the nearest 8-bit value.

| Input | Windows decode | Windows peak | WSL decode | WSL peak |
| --- | --- | --- | --- | --- |
| Grayscale 1 | 56 ms | 9864 KiB | 56 ms | 6808 KiB |
| Grayscale 8 | 91 ms | 10628 KiB | 101 ms | 7636 KiB |
| Grayscale 16 | 141 ms | 15856 KiB | 178 ms | 10708 KiB |
| Indexed 8 | 134 ms | 12876 KiB | 113 ms | 7636 KiB |
| Grayscale with alpha 8 | 150 ms | 13804 KiB | 149 ms | 8596 KiB |
| Grayscale with alpha 16 | 252 ms | 15384 KiB | 244 ms | 10504 KiB |
| RGB8 | 190 ms | 12732 KiB | 209 ms | 7636 KiB |
| RGBA8 | 243 ms | 12184 KiB | 245 ms | 8368 KiB |
| RGBA16 | 498 ms | 13504 KiB | 434 ms | 8592 KiB |

Each timing covers one release call to `Png.Decode` after reading the file. The output contains 1048572 bytes.
Memory covers the whole comparison process, including the reference data.
Windows sampled the peak working set. Linux reported maximum resident memory with `/usr/bin/time`.
These samples depend on system load.

## 3. JPEG

Start after [MP3](audio/formats.md#mp3). Support 8-bit Huffman-coded baseline images first, then progressive scans.
Decode grayscale and YCbCr with 4:4:4, 4:2:2 and 4:2:0 sampling. Set output alpha to 255.

Check odd dimensions, restart markers, multiple scans and refinement of earlier coefficients.
Reject missing tables, invalid scan sequences and truncated entropy data.
Compare channels with independent reference images. Record the rounding and chroma interpolation tolerances before comparison.

## 6. WebP

Start after [Ogg Vorbis and Ogg Opus](audio/formats.md#later-formats).
Validate RIFF chunk lengths, padding and canvas dimensions. Decode VP8 and VP8L still images.
Support the extended header and alpha data. Report animation as unsupported.

Compare lossless RGBA bytes exactly. Check alpha separately for lossy images and record the color tolerance.
Test transparent sprite edges, mismatched dimensions, missing chunks and truncated payloads.

## Shared checks

- Decode without a window or graphics device. Return straight-alpha RGBA8 pixels for the [existing renderer](graphics.md).
- Bound input, output and temporary storage. Check dimensions and size calculations before allocation.
- Distinguish invalid data, unsupported features and exceeded limits. Return no partial image on failure.
- Run the same fixtures on Windows and WSL. Record reference sources, peak memory and decode time.
- Upload a decoded image with the installed SDK. Compare the rendered result with the same pixels supplied directly.
