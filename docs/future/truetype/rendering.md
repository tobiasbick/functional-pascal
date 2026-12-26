# Vulkan text rendering

Phases 4 to 6 of the [TrueType plan](README.md) address scaling.
First verify [coverage atlases](rasterizer.md) at 1:1 with the existing straight-alpha sprite pipeline.
Keep the [Vulkan shader guide](../../pascal/std/graphics/vulkan/shaders.md) as the reference for implemented behavior.

## Phase 4 linear sampling

Add a per-texture filter choice with nearest sampling as the default.
Carry it from the [scene asset](../../../src/fpas/std/game/scene2d.fpas) through [upload](../../../src/fpas/std/game/loop/desktop/presentation.fpas)
to the [texture slot](../../../src/fpas/std/graphics/vulkan/textures.fpas).

- Create and release a linear sampler beside the nearest sampler in [descriptors](../../../src/fpas/std/graphics/vulkan/descriptors.fpas).
- Keep clamp-to-edge addressing and mip level zero. Bind the selected sampler on upload and slot reuse.
- Use linear sampling for scaled coverage atlases. Keep pixel art and the built-in bitmap atlas on nearest sampling.
- Test mixed textures in one frame, slot replacement and shutdown after partial initialization.
- Verify identical pixel-art output and inspect adjacent glyphs for bleeding at fractional scales.

## Phase 5 single-channel SDF

Bake a signed distance field (SDF) only for text that needs a wider scale range.
Start with 40 texels per em and a spread of six texels.
Keep these values configurable and record them with each atlas.

1. Find the nearest boundary of the filled shape. Exclude internal edges in overlapping contours.
2. Use positive distances inside. Map `[-Spread, +Spread]` to `[0, 1]` and store the result in alpha.
3. Include the spread in the source rectangle and adjust offsets and destination size. Keep separate filtering gutters.
4. Require `Encoding.Linear` and linear sampling for distance data. Reject mismatched uploads.
5. Select the fragment shader independently of `Blend`. Retain the existing `Over` factors for text.

Carry the shader choice through scene preparation, batching and [pipeline selection](../../../src/fpas/std/graphics/vulkan/pipeline.fpas).
Include it in batch keys and preserve paint order for both `Fit` and `Cover`.
Keep solid fills on their bitmap pipeline. Preserve the existing vertex layout and instance stride.

Build the fragment module in [FPAS](../../../src/fpas/std/graphics/vulkan/shaders.fpas).
Extend [SPIR-V validation](../../../src/fpas/std/graphics/vulkan/spirv.fpas) for the instructions the module emits.
Test [module creation](../../../src/fpas/std/graphics/vulkan/modules.fpas) and cleanup with Vulkan validation enabled.

```text
distance = sample(texture, uv).a - 0.5
width = max(fwidth(distance), 0.0001)
coverage = clamp(distance / width + 0.5, 0.0, 1.0)
outColor = vec4(tint.rgb, tint.a * coverage)
```

Compare coverage and SDF at 0.5×, 1×, 2× and 4× on Windows and Linux.
Check thin strokes, sharp corners, overlaps and accented text at the same logical sizes.
Measure release bake time, atlas bytes and frame times on the same scenes.
Keep coverage as the baseline. Defer outlines and shadows until the scaling tests pass.

## Phase 6 decision

Evaluate multi-channel signed distance fields (MSDF) only if a target scene shows unacceptable corner rounding with SDF.
Record the failing size and glyphs first.
Compare edge coloring, per-channel distances and median reconstruction against the same phase 5 scenes.
Adopt MSDF only if it resolves those failures within the application's memory and frame budgets.
Otherwise stop at phase 5.
