# Vulkan rendering support

This plan covers the optional Vulkan backend changes needed for phase 4 (linear filtering and SDF/MSDF rendering).
Return to the [TrueType overview](README.md) or review [Vulkan shaders](../../pascal/std/graphics/vulkan/shaders.md) for the implemented pipeline.

## Current constraints

- [descriptors.fpas](../../../src/fpas/std/graphics/vulkan/descriptors.fpas) creates one global sampler with nearest filtering (`Mag = 0`, `Min = 0`) and mip level zero.
- [pipeline.fpas](../../../src/fpas/std/graphics/vulkan/pipeline.fpas) builds four pipelines (`Over` and `Additive` for `Fit` and `Cover`) using straight-alpha blending (`SRC_ALPHA`, `ONE_MINUS_SRC_ALPHA`).
- [modules.fpas](../../../src/fpas/std/graphics/vulkan/modules.fpas) loads fixed SPIR-V modules generated directly in FPAS by [shaders.fpas](../../../src/fpas/std/graphics/vulkan/shaders.fpas) and validated by [spirv.fpas](../../../src/fpas/std/graphics/vulkan/spirv.fpas).
- [textures.fpas](../../../src/fpas/std/graphics/vulkan/textures.fpas) supports whole-image uploads and waits on the in-flight fence before reusing a slot.

Phase 2 (anti-aliased bitmap atlas) works without changing any Vulkan shader or pipeline when rendered at 1:1 logical pixels.
Scaled windows (such as `ScaleMode.Cover` on 1080p or 4K) benefit from linear filtering.

## Step 1: Sampler filter selection

Add a texture filter option (`Filter.Nearest`, `Filter.Linear`) to the texture upload or sampler configuration in `Std.Graphics`.

- Keep `Filter.Nearest` as the default so pixel-art sprites and the 5×7 bitmap UI remain crisp.
- Allocate one additional `VkSampler` with `Mag = 1` (`VK_FILTER_LINEAR`) and `Min = 1` (`VK_FILTER_LINEAR`) in [descriptors.fpas](../../../src/fpas/std/graphics/vulkan/descriptors.fpas).
- Select the matching sampler when binding a descriptor in `Descriptors.Bind`.
- Use `CLAMP_TO_EDGE` addressing on both samplers so padded atlas borders do not wrap.

Check whether `Image.Space` must use `Encoding.Linear` for distance-field textures.
Do **not** store SDF or MSDF values in an sRGB texture format (`43`), because hardware sRGB decoding warps the linear distance values.

## Step 2: SDF and MSDF SPIR-V fragment shader

Extend [spirv.fpas](../../../src/fpas/std/graphics/vulkan/spirv.fpas) with only the opcodes needed by the text fragment shader, then add a module builder to [shaders.fpas](../../../src/fpas/std/graphics/vulkan/shaders.fpas).

### Single-channel SDF formula

```text
dist = sample(tex, uv).a - 0.5
edgeWidth = max(fwidth(dist), 0.0001)
alpha = clamp(dist / edgeWidth + 0.5, 0.0, 1.0)
outColor = vec4(tint.rgb, tint.a * alpha)
```

### Three-channel MSDF formula

```text
sampleRgb = sample(tex, uv).rgb
sd = max(min(sampleRgb.r, sampleRgb.g), min(max(sampleRgb.r, sampleRgb.g), sampleRgb.b)) - 0.5
edgeWidth = max(fwidth(sd), 0.0001)
alpha = clamp(sd / edgeWidth + 0.5, 0.0, 1.0)
outColor = vec4(tint.rgb, tint.a * alpha)
```

`OpFwidth` (`209`) requires only the base `Shader` capability in fragment shaders.
Verify every new opcode (`OpFwidth`, `OpFOrdGreaterThan`, `OpSelect`, and `OpExtInst` for `FClamp`, `FMin`, and `FMax`) in the `Shape` validator inside [spirv.fpas](../../../src/fpas/std/graphics/vulkan/spirv.fpas), then test against Vulkan validation layers.

## Step 3: Pipeline integration

- Add a `Blend.Sdf` or `ShaderMode` variant (keep `Over` and `Additive` unchanged).
- Build the SDF/MSDF fragment pipeline in [pipeline.fpas](../../../src/fpas/std/graphics/vulkan/pipeline.fpas) with the same straight-alpha blend factors as `Over`.
- Route solid UI rectangles through the standard `Over` pipeline, or use a reserved SDF region where distance is `1.0`.
- Keep vertex layout and instance stride unchanged so text quads share the same dynamic instance buffer.

## Optional visual effects

Once the SDF/MSDF fragment shader exists, the same atlas can support:

- **Outlines:** evaluate a second threshold below `0.5` and blend an outline color behind the glyph ink.
- **Soft drop shadows:** emit a second offset quad with wider edge smoothing and lower alpha.
- **Crisp zoom:** compute screen-space pixel range with `fwidth` so edges stay sharp regardless of camera zoom.

## Tests

- Run existing Vulkan graphics tests with validation layers enabled to confirm zero new warnings.
- Render the same glyph at `0.5×`, `1×`, `2×`, and `4×` scale and verify smooth, artifact-free edges.
- Confirm pixel-art sprites still use `Filter.Nearest` and produce identical output.
- Confirm distance-field uploads reject or warn on `Encoding.Srgb` when the SDF path is selected.
