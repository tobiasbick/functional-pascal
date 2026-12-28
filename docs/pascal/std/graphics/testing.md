# Verify 2D drawing

Run the checks from the repository root with a [current SDK](../../program-structure/build/bootstrap.md).
On Windows use `bin/fpas.exe`. The default tests require no display or Vulkan loader.

```sh
bin/fpas test tests/fpas/std/graphics-tests.fpasproj
bin/fpas test --filter Tests.Native.Graphics tests/native/native-tests.fpasproj
```

The portable checks cover the corners, margins, cropped grids, zoom and a resize after a click.
They also cover negative coordinates, extreme positions, row padding and limits on allocations and commands.
The [PNG checks](png.md#source) compare 15 color and depth combinations in both scan orders at four sizes.
They cover packed samples, all five filters, palette limits, transparency keys and truncated passes.
They also check split chunks, zlib window limits, stored blocks, fixed and dynamic codes, checksums and unsupported inputs.
The [JPEG tests](jpeg.md#source) compare every pixel with independent grayscale and color references.
They check single and multiple scans, successive approximation, restart markers and decoder limits.
The [TrueType tests](truetype.md#source) build synthetic faces and inject local search paths into a child process.
They compare exact areas and a 64 × 64 sample grid with the coverage of each test pixel.
The native font probe checks the actual curve subdivision and replaces a file between discovery and loading.
The native tests build the programs and reject corrupted shader modules.
They check heap limits, memory types, cleanup after a failed binding, texture ownership, invalid commands and delayed destruction.
Mesh probes check a texture change and invalid vertex after triangle 8192.
They grow buffers across that boundary and reuse them for smaller frames.
The UI probes check draw ranges, vertex indices, fractional clipping, viewport scaling and the readback budget.
The mapping probe checks that a failed readback releases the mapping.
They check device padding, exact allocation on a tight heap and cleanup on device loss.
Shader tests reject reversed mesh and UI stages, a wrong version and truncated instructions before module creation.
Simulated driver calls check flush and invalidate order, missing map addresses and cleanup after device loss.
They also check both sampler configurations, cleanup after each partial setup and rejection of unsupported linear filtering.
The [private fixture](../ui/window/testing.md) first checks that the installed SDK rejects internal imports.
It builds the probes with a temporary copy of the library.

## Compare Vulkan pixels

Set `FPAS_TEST_VULKAN=yes` on a desktop with Vulkan to run the pixel and texture lifetime probes after the build.
Without the variable the test checks compilation and visibility of private units only.
For WSL with Mesa Lavapipe, set `VK_DRIVER_FILES=/usr/share/vulkan/icd.d/lvp_icd.json` for the test process.
This selects the software driver and avoids diagnostics from other installed Vulkan drivers.

```sh
FPAS_TEST_VULKAN=yes bin/fpas test --filter Tests.Native.Graphics.Renderer.OffscreenPixels tests/native/native-tests.fpasproj
```

In PowerShell, set the variable for this check and restore its previous value afterwards.

```powershell
$previous = $env:FPAS_TEST_VULKAN
try {
    $env:FPAS_TEST_VULKAN = 'yes'
    bin/fpas.exe test --filter Tests.Native.Graphics.Renderer.OffscreenPixels tests/native/native-tests.fpasproj
} finally {
    $env:FPAS_TEST_VULKAN = $previous
}
```

The probe opens a native window for device selection.
It renders to a separate sRGB image and copies the result to a host-visible buffer.
For color sprites and distance ramps, it checks all four channels at every pixel against an independent FPAS rasterizer.
A mismatch reports the scene, capacity, sample coordinates and both RGBA values.
Run 63 scenes with the reference strip, a two-sprite capacity and the default capacity.
For each capacity, upload the same sRGB atlas from padded RGBA rows and from a four-bit indexed Adam7 PNG.
Compare the two uploads against the same reference strip. The PNG has a partial alpha table.
The two indexed runs must reproduce the reference strip bytes exactly.
For each capacity, also draw a 9 × 7 image from a progressive 4:2:0 JPEG and a direct RGBA upload.
The direct upload uses the pixels from the independent PPM reference. Both draws must produce identical bytes.
For each capacity, upload a [TrueType atlas](truetype.md) from a synthetic quadratic outline and a rectangle.
Draw the same 7 × 7 glyph at 1:1 with a translucent tint. Both filters must produce identical bytes.
The probe checks the expected number of visible instances and draws for each of the 450 comparisons.

- Compare untinted opaque sRGB texels from nearest sampling exactly. Require an exact zero for a fully transparent background.
- Allow a difference of two byte values per channel after interpolation, blending or linear-to-sRGB conversion.
  The reference rounds to bytes after each layer.
- Compare both orders of two overlapping textures, a transparent edge, a clipped source and a translucent clear.
  Magenta guard columns detect atlas bleed. Two padding bytes separate adjacent rows.
- Check both flips, pivots, tint, additive color and source-over alpha.
  Keep different clips in one batch. Change the blend mode to force separate draws.
  Split five compatible sprites into runs of two, two and one.
- Test integer scales 1 to 4, zoom, odd margins and cropping.
  Scroll adjacent rectangles across a world coordinate of −1000000000.
- Mix nearest and linear sampling in the same frame in `Fit` and `Cover`. Check flips, zoom, clipping, clamp-to-edge and both RGB encodings.
  Reuse one descriptor for nearest, linear and nearest uploads. The last draw must reproduce the first one exactly.
- Draw two neighboring glyphs at 0.75×, 1.5× and 1.5× with a horizontal crop.
  Remove the other glyph from the reference image for each draw. Compare the packed image with those isolated samples.
- Mix color sprites with a diagonal distance ramp in `Fit` and `Cover`.
  Check both blend modes, constant distances on either side of the midpoint, tint, clipping and descriptor reuse.
  Verify that the renderer creates the two distance pipelines on demand and releases them at shutdown.
- Draw two synthetic glyphs at 20 logical pixels per em with coverage and [distance fields](truetype.md#scale-text-with-a-distance-field).
  Test 0.5×, 1×, 2× and 4×. Compare the alpha of the reference strip with 64 samples per pixel of the ideal shapes.
  For each feature, divide the sum of absolute alpha differences by the sum of ideal alpha.
  Check the stem, sharp corner, overlapping contours and detached accent separately.
  Require identical RGBA bytes across the three batch capacities.
  Pass `--measure` to the pixel probe to print the errors in parts per thousand.

Run with the Vulkan validation layer when it is available. The [fixed module checks](vulkan/shaders.md) cover the FPAS shader interface.

## Check the displayed frame

Run the [interactive example](texture.md) and try the pointer controls before and after a resize.
Use the following probe to check the public renderer.

```sh
bin/fpas run tests/native/graphics/texture.fpas
bin/fpas run tests/native/graphics/texture.fpas -- --fullscreen
```

On Linux add `--x11` or `--wayland` after `--` to select a desktop.
The probe uploads eight bytes from two padded rows and checks byte, slot and command limits.
A stale revision must preserve the upload count for the next submission.
A clipped quad produces no draw. A stale ID still fails validation when clipped.
The probe draws a sprite with one triangle, then 8193 triangles, then one triangle again.
It checks the draw count and geometry bytes after each change.
The probe releases, uploads and draws again in the same slot with alternating filters.
It reopens the renderer on the same window and rejects the old ID.

`--fullscreen` switches to borderless mode and back after the first upload and after each of three slot reuses.
It leaves the physical display resolution unchanged.
Each transition must draw two visible sprites in one call without another upload.
On Wayland, the probe waits for the mapped surface to enter its output.
Check the final line for `texture lifecycle passed`.

Run [Sunset Harbor](harbor.md) with an installed SDK and test both directions of the boat.
Use the [sprite benchmark](benchmark.md) for larger command lists.

## Source

- [Portable graphics test project](../../../../tests/fpas/std/graphics-tests.fpasproj)
- [Grid and pointer tests](../../../../tests/fpas/std/graphics/coordinates.fpas)
- [Image and budget tests](../../../../tests/fpas/std/graphics/images.fpas)
- [Native test entry points](../../../../tests/native/graphics/renderer.fpas)
- [UI geometry and readback bounds](../../../../tests/native/graphics/overlay.fpas)
- [Shader mutations](../../../../tests/native/graphics/shaders.fpas)
- [Shader module selection and partial cleanup](../../../../tests/native/graphics/modules.fpas)
- [Memory and resource checks](../../../../tests/native/graphics/resources.fpas)
- [Sampler creation, failed setup and format support](../../../../tests/native/graphics/samplers.fpas)
- [Heap limits and partial allocation checks](../../../../tests/native/graphics/allocations.fpas)
- [Coherent and noncoherent mapping checks](../../../../tests/native/graphics/mapping.fpas)
- [Pixel probe project](../../../../tests/native/graphics/pixels.fpasproj)
- [Offscreen target and readback](../../../../tests/native/graphics/pixels.fpas)
- [Ordered scenes and expected counters](../../../../tests/native/graphics/scenes.fpas)
- [Mixed filters and adjacent glyphs](../../../../tests/native/graphics/filtering.fpas)
- [Distance ramps and glyph scenes](../../../../tests/native/graphics/distance.fpas) and [geometric reference](../../../../tests/native/graphics/quality.fpas)
- [Reference rasterizer](../../../../tests/native/graphics/reference.fpas)
- [Public texture lifetime probe](../../../../tests/native/graphics/texture.fpas)
