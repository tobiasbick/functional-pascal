# TrueType gaps

## Phase 6. Multi-channel signed distance fields

**Deferred.** Consider a multi-channel signed distance field (MSDF) only if a glyph shows excessive corner rounding in an application.
Use [coverage and single-channel signed distance fields (SDF)](../pascal/std/graphics/truetype.md#scale-text-with-a-distance-field) as the baseline.

The [Vulkan pixel test](../pascal/std/graphics/testing.md#compare-vulkan-pixels) measures the sharp corner of a synthetic glyph at 20 logical pixels per em.
It divides the sum of absolute alpha errors by the sum of ideal alpha values.
At 4× magnification, the SDF corner error was 10 parts per thousand on Windows and 11 on Linux with Mesa Lavapipe.
The coverage error was 147 parts per thousand on both targets.
The application checks showed no visible corner defect that justified another format.

### How to evaluate MSDF

1. Record the scene, font face, glyph, logical size, display scale and SDF settings that reproduce the defect.
2. Assign contour edges to color channels.
3. Store the signed distance for each channel.
4. In the fragment shader, use the median of the three samples to reconstruct the distance.
5. Compare coverage, SDF and MSDF in the failing scene and the pixel test on Windows and Linux.
   Check sharp corners, thin strokes, overlaps and detached accents at 0.5×, 1×, 2× and 4×.
6. Use the [release benchmark](../pascal/std/graphics/truetype.md#measure-an-atlas) to compare bake time, atlas bytes, peak temporary memory and frame times.

Adopt MSDF only if it corrects the visible defect and meets the application's memory and frame time budgets.
