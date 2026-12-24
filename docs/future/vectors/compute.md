# Phase 4. Vulkan compute

Start after the [CPU review](simd.md). Select a workload with many independent items and a consumer on the GPU.
Use particle motion followed by drawing as the first experiment. Keep a CPU reference with the same initial state.
The first implementation uses a fixed compute shader. It needs no new FPAS syntax.

## 4.1 Establish device and ownership rules

Review the [Vulkan setup](../../pascal/std/graphics/vulkan/setup.md) and [frame submission](../../pascal/std/graphics/vulkan/submission.md) contracts.
The presenter owns the device and permits at most one outstanding graphics submission.
The [namespace policy](../../specs/std-namespaces.md) assigns `Std.Graphics.Vulkan.*` to the public Vulkan unit.
Keep `Std.Graphics.Vulkan.Compute` internal for the experiment. Review its placement before exposing a public unit.

1. Reuse the Vulkan loader and device selection code. Keep ordinary math, audio and window programs independent of Vulkan.
2. For the drawing experiment, require one queue family that supports graphics and compute. Retain the existing presentation checks.
3. Query workgroup dimensions, invocation limits, storage buffer limits, alignment, memory types and timestamp support.
4. Keep compute optional during graphics selection. If unavailable, keep existing drawing available and run the CPU particle update.
5. Return a specific error for an explicit compute request that the device cannot satisfy.
6. Let a scoped owner create buffers, descriptors, pipelines and completion state. Keep device handles private.

Start with one queue for compute and drawing. Defer separate compute queues and transfers between queue families.
Use a test path without a surface for arithmetic and buffer checks where the device permits it.

## 4.2 Prove one dispatch

Implement one fixed kernel that adds a bounded integer offset to each input element.
Choose values whose sums fit the element type. Use distinct input and output buffers.
Compare every output element with the CPU result before attempting particles.

| Step | Work and check |
| --- | --- |
| Interface | Specify element size, byte offsets, stride, descriptor bindings, access mode, element count and workgroup size. |
| Storage | Check size arithmetic and device limits before allocation. Use staging buffers where host access requires a copy. |
| Shader | Build a fixed SPIR-V module in FPAS. Verify the entry point, local size, bindings and layout before creating the pipeline. |
| Dispatch | Skip empty input. Round the group count up without overflow. Guard invocations outside the logical count before any access. |
| Completion | Make writes visible to the next consumer. Wait for completion before reading host data or reusing storage. |
| Cleanup | Release temporary objects on partial failure. Retire submitted resources only when their use has ended. |

Follow the [fixed shader checks](../../pascal/std/graphics/vulkan/shaders.md) for the new module's exact interface.
Do not accept arbitrary shader binaries through those checks.
Compare the host byte layout with the [Vulkan shader memory layout](https://docs.vulkan.org/guide/latest/shader_memory_layout.html).
Never copy a managed FPAS record or an array header directly into a device buffer.

Test counts of zero, one, one less than a workgroup, one full workgroup and one extra element.
Add tests for invalid sizes, unsupported local sizes, missing bindings, allocation failure and corrupted shader instructions.
Use sentinel values around the output range. Verify that an incomplete group leaves them intact.

## 4.3 Keep particle state on the GPU

1. Generate positions, velocities, lifetimes and colors from a fixed seed. Use a fixed simulation step.
2. Define a buffer schema with explicit component formats, offsets and stride. Upload initial state once.
3. Give each invocation one particle. Read the previous state and write the next state into a second buffer.
4. Alternate the two buffers after successful submission. Keep simulation time independent of presentation retries.
5. Define a draw path that consumes the output directly. Compare a dedicated particle layout with the [sprite instance layout](../../pascal/std/graphics/vulkan/batches.md).
6. Keep existing sprite ordering, pixel rounding, texture selection and draw counts unchanged for unrelated draws.
7. Read back selected frames only for validation. Leave the timed direct drawing path free of per-frame readback.

Define numerical limits before running the comparison. Use exact checks for counts, identifiers and integer fields.
For floating-point positions, specify the absolute and relative tolerances and the maximum drift after a fixed number of steps.
Check visible results with a reference image and a documented pixel tolerance.
Preserve exact CPU behavior for gameplay that depends on deterministic collisions.

### Synchronization and recovery

Use the [Vulkan synchronization examples](https://docs.vulkan.org/guide/latest/synchronization_examples.html) to identify producer and consumer access.
Select commands supported by the negotiated Vulkan version and enabled features.

| Producer | Consumer | Required action |
| --- | --- | --- |
| Host upload | Transfer or compute read | Flush noncoherent writes and order the upload before use. |
| Transfer write | Compute read | Make the copied data visible to the shader. |
| Compute write | Next compute step | Order writes before the next read and protect the buffer from premature reuse. |
| Compute write | Draw | Make writes visible to vertex input or shader reads according to the selected draw path. |
| Compute write | Host check | Order any readback copy, wait for completion and invalidate noncoherent host memory before reading. |

Use bounded waits. Return control to the event loop on timeout and retain resources that are still in use.
Test minimized windows, resize, a deferred presentation, failed submission, device loss and shutdown during work.
On device loss, report the failure. Restart from a known CPU checkpoint or reset the visual effect explicitly.
Do not claim continuity when the only copy of the state was on the lost device.

## 4.4 Measure and decide

Compare all three particle paths in the [measurement plan](measurements.md).
Keep the visible output, seed, time step, display mode and presentation policy fixed.
Report CPU update time, preparation, transferred bytes, queue waits, GPU time when available, frame time and peak device memory.
Measure pipeline creation separately. Account for timestamp resolution and wraparound when collecting GPU results.

If FIFO presentation limits all paths to the display refresh rate, record missed refresh intervals and host waits.
Repeat the comparison with the same offscreen target for all paths. Measure from the start of simulation through draw completion.
Increase the particle count until at least one path misses the frame budget or reaches a device limit.
Report offscreen throughput and displayed frame time separately. A shorter queue wait alone does not establish a higher frame rate.

Run native checks on Windows and Linux with a physical GPU where available.
Use Vulkan validation when available. Record software devices and missing hardware coverage separately.
Require clean validation, bounded memory use, correct recovery and repeatable improvement in complete frame time.
Publish the crossover range and the fallback policy. If the GPU path loses, keep the CPU path and record the reason.

Review a public compute API only after a second workload, such as image processing, demonstrates shared requirements.
Specify device ownership, typed errors, supported formats, dispatch limits and synchronization before publishing it.

## 4.5 Evaluate an FPAS to SPIR-V backend

This study is optional. Start only if maintaining multiple fixed shaders becomes a measured development cost.
Compare a restricted FPAS backend with the fixed shader path on the same two kernels.

1. Define a small subset with primitive values, explicit buffer access, bounded control flow and one output owner per invocation.
2. Exclude managed allocation, recursion, host imports, exceptions and shared writes without a defined ordering rule.
3. Specify how to handle overflow, invalid indices, floating-point differences and runtime diagnostics before selecting any operation.
4. Reject unsupported constructs in the shared semantic driver. Lower only a checked target to SPIR-V.
5. Verify the module interface against the host layout. Compare generated and fixed kernels on identical inputs.
6. Test matching failures for `check` and `build`, cached checks, successful execution and source locations.
7. Estimate compiler maintenance, build time and runtime benefit. Submit a separate design if the study supports it.

Do not extend FPAS syntax or add a third-party DLL without explicit user approval.
End the study if the subset cannot preserve its documented behavior or offers no practical benefit.

## Outcome

Phase 4 is complete on x86-64 Windows (physical AMD Radeon 890M Vulkan GPU) and x86-64 Linux (physical Intel HD Graphics 500 Vulkan GPU and WSL2 Mesa Lavapipe).
`Std.Graphics.Vulkan.Compute*` remains internal to the standard library, enforces strict SPIR-V 1.0 interface validation, proves bounded `AddOffset` dispatch with surrounding sentinels, and runs all three offscreen particle paths (`CPU+Upload+Draw`, `GPU+Readback+Draw` and `GPU+DirectDraw`) with matching particle state and pixels.
`GPU+DirectDraw` outperforms `CPU-AoS+Upload+Draw` and auto-vectorized `CPU-SoA+Upload+Draw` across `N = 256..262144` on both physical GPUs with zero per-frame host transfer (Windows Radeon 890M: 1.77×–145.9× vs AoS and 1.23×–16.6× vs SoA-AVX2; Linux Intel HD Graphics 500: 2.93×–48.8× vs AoS and 1.66×–11.4× vs SoA-SSE2); `GPU+Readback+Draw` loses to CPU-SoA below `N = 4,096` on both platforms.
A public compute API is deferred until a second GPU workload requires shared abstractions, and the optional FPAS-to-SPIR-V backend (4.5) is deferred because the four fixed shaders and validator fit in 507 lines of pure FPAS.
See [results.md](results.md) for full Windows and Linux crossover data, validation results and runtime/readback fixes.

## Source

- [Headless compute device and limits](../../../src/fpas/std/graphics/vulkan/compute/device.fpas)
- [Fixed SPIR-V 1.0 compute and particle shaders](../../../src/fpas/std/graphics/vulkan/compute/shaders.fpas)
- [Compute pipelines, barriers, timestamps and AddOffset](../../../src/fpas/std/graphics/vulkan/compute.fpas)
- [Offscreen particle simulator and three draw paths](../../../src/fpas/std/graphics/vulkan/compute/particles.fpas)
- [Vulkan compute conformance probe](../../../tests/native/graphics/compute.fpas)
- [Offscreen particle crossover benchmark](../../../tests/native/graphics/compute_measure.fpas)
