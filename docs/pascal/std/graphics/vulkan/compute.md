# Internal Vulkan compute

The internal `Std.Graphics.Vulkan.Compute*` units support bounded compute dispatches and offscreen GPU particle simulation on Vulkan 1.0 devices.
These units remain internal to the standard library and do not expose device handles or arbitrary shader binaries.
Ordinary math, audio and window programs remain independent of Vulkan.

## Device selection and limits

`Std.Graphics.Vulkan.Compute.Device` opens a scoped headless Vulkan session without requiring a window or surface.
It prefers discrete, then integrated, then virtual, then CPU devices with a combined graphics and compute queue family.
`QueryLimits` reads `VkPhysicalDeviceLimits` (`maxStorageBufferRange`, `minStorageBufferOffsetAlignment`, `maxComputeWorkGroupCount[0]`, `maxComputeWorkGroupInvocations`, `maxComputeWorkGroupSize[0]`, `timestampPeriod` and `timestampValidBits`) through a typed `@C.Layout` record.
When Vulkan compute is unavailable, callers retain the CPU particle path and standard drawing path.

## Fixed SPIR-V 1.0 shaders

`Std.Graphics.Vulkan.Compute.Shaders` emits four fixed SPIR-V 1.0 modules in pure FPAS:

- `AddOffset(LocalSize)`: adds a push-constant `int32` offset to each `in[gid]` for `gid < count`.
- `ParticleStep(LocalSize)`: integrates 32-byte `{ vec4(px, py, vx, vy), vec4(life, r, g, b) }` particles from binding 0 into ping-pong binding 1 for `gid < count`.
- `ParticleVertex` and `ParticleFragment`: draw 2×2-pixel instanced triangle strips directly from the 32-byte storage/vertex buffer.

`Shaders.Valid` checks the SPIR-V header, ID bounds, execution model, entry point name, local workgroup size, bindings, bounds guard (`OpUGreaterThanEqual`) and terminating instruction before `vkCreateShaderModule`.

## Dispatch, synchronization and particle direct draw

`Std.Graphics.Vulkan.Compute` validates counts, local sizes and storage byte limits, computes overflow-safe group counts, records explicit buffer barriers and reads 64-bit GPU timestamps masked by `timestampValidBits`.
`RunAddOffset` surrounds the output range with leading and trailing `int32` sentinel values to confirm out-of-range invocations leave adjacent memory intact.

`Std.Graphics.Vulkan.Compute.Particles` allocates ping-pong `StorageVertex` buffers and a 400×400 `R8G8B8A8_UNORM` offscreen target.
It supports three paths from the same initial state:

1. `RunCpuUploadDraw` and `RunCpuSoaUploadDraw`: step on the CPU, upload and draw.
2. `RunGpuReadbackDraw`: dispatch on the GPU, copy to a `HOST_CACHED` readback buffer, re-upload and draw.
3. `RunGpuDirectDraw`: dispatch on the GPU, issue a `COMPUTE_SHADER -> VERTEX_INPUT` buffer barrier and draw directly from the destination buffer with zero per-frame host transfer.

## Verification

`Tests.Native.Graphics.Contracts.VulkanComputeDispatchAndParticles` verifies private visibility (`FP3002`), SPIR-V rejection of malformed modules, `AddOffset` sentinels for counts `0, 1, 63, 64, 65, 1024`, 60-step `ParticleStep` accuracy (`<= 1e-4` against CPU `float32`) and matching 400×400 pixels across all three draw paths.
Use `tests/native/graphics/compute_measure.fpas` to compare steady-state offscreen frame times, GPU timestamps, transfer bytes and peak device memory across particle counts.

## Source

- [Headless compute device and limits](../../../../../src/fpas/std/graphics/vulkan/compute/device.fpas)
- [Fixed SPIR-V 1.0 compute and particle shaders](../../../../../src/fpas/std/graphics/vulkan/compute/shaders.fpas)
- [Compute pipelines, barriers, timestamps and AddOffset](../../../../../src/fpas/std/graphics/vulkan/compute.fpas)
- [Offscreen particle simulator and three draw paths](../../../../../src/fpas/std/graphics/vulkan/compute/particles.fpas)
- [Pure particle state, generator and CPU steppers](../../../../../src/fpas/std/graphics/vulkan/compute/particles/model.fpas)
- [Vulkan compute conformance probe](../../../../../tests/native/graphics/compute.fpas)
- [Offscreen particle crossover benchmark](../../../../../tests/native/graphics/compute_measure.fpas)
