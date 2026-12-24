# Vectors, SIMD and GPU compute

This proposal covers four phases. All four phases have been implemented and verified on x86-64 Windows and x86-64 Linux (WSL2 Ubuntu); see the [consolidated results and decisions](results.md).
The [handbook](../../pascal/README.md) describes the shipped features (`Std.Math.Linear`, native SIMD loop vectorization and audio mixer fast path).

## Status

| Phase | Status | Outcome |
| --- | --- | --- |
| 1. [Linear algebra](math.md) | Complete | Shipped `Std.Math.Linear` (`float64`, 80 routines), tests, example, benchmark and handbook docs |
| 2. [Native storage and automatic SIMD](compiler.md) | Complete | Shipped SROA/inlining/MXCSR elision, inline `float32` SSE2 and SSE2/AVX2 loop vectorization; deferred inline record arrays |
| 3. [Explicit CPU SIMD](simd.md) | Complete | Retained internal stereo audio fast path; omitted public `Std.Simd` and deferred primitive SIMD types |
| 4. [Vulkan compute](compute.md) | Complete | Shipped internal `Std.Graphics.Vulkan.Compute*`, verified dispatches and particle direct draw; deferred public compute API and FPAS-to-SPIR-V backend |

Physical Linux GPU timing, physical audio endpoint underrun tests and Vulkan validation-layer runs remain open and are tracked in [results.md](results.md#open-and-untested-targets).

## Goals

- Give game code one set of operations for geometry and transformations.
- Speed up ordinary FPAS loops without changing their results or runtime diagnostics.
- Give library authors access to explicit parallel operations when the compiler misses a measured opportunity.
- Keep large, independent graphics workloads on the GPU between simulation and drawing.

A mathematical vector represents one quantity, such as a velocity.
SIMD stands for single instruction, multiple data. One instruction operates on independent values in separate lanes.
For example, four lanes can hold the horizontal velocities of four particles.
A GPU dispatch runs a compute shader over groups of invocations. It needs an explicit data layout and synchronization.
Choosing a mathematical type alone selects neither a CPU instruction nor a device.

## Work order

Start with the [reference measurements](measurements.md). Save the inputs, expected outputs and release results before changing production code.

| Phase | Deliverable | Decision at the end |
| --- | --- | --- |
| 1 | [Linear algebra](math.md) in the standard library | Can games use the scalar API without changing integer physics or pixel coordinates? |
| 2 | [Native storage and automatic SIMD](compiler.md) | Which optimizations preserve FPAS behavior and improve complete workloads? |
| 3 | [Explicit SIMD](simd.md) for library code | Does a public API solve a measured problem that phase 2 leaves open? |
| 4 | [Vulkan compute](compute.md) for independent jobs | At what workload size does device execution improve frame time after all transfers and waits? |

Review the phases in order. Record a decision to defer a phase if its entry conditions fail.
Phase 4 can proceed after that review without a public SIMD API.
The optional [FPAS to SPIR-V study](compute.md#45-evaluate-an-fpas-to-spir-v-backend) follows a working compute pipeline.

## Scientific computing

[Science phase 2](../science/linear.md) uses the linear algebra from vector phase 1.
Keep the vector routines independent of physical quantities. The science units own conversions and quantity-specific results.
Use [numerical workloads](../science/numerics.md) and [signal processing](../science/signal.md) to test CPU optimizations.
Apply the [science verification rules](../science/verification.md) before comparing throughput.
Science programs must retain a scalar CPU path without a graphics device.

## Workload choices

| Workload | First choice | Constraint |
| --- | --- | --- |
| Camera and transforms | Scalar math, then automatic SIMD across many objects | Keep world units and pixel rounding explicit. |
| Fixed-tick collisions | Existing [integer physics](../../pascal/std/game/physics2d.md) | Preserve contact order and exact positions. |
| Real-time mixing and resampling | CPU blocks with a scalar path | Finish on time without waiting for a GPU queue. |
| Image conversion | CPU loops, then explicit SIMD if needed | Include format conversion and output allocation in the comparison. |
| Particle simulation and drawing | CPU reference, then Vulkan compute | Keep particle state on the device across frames. |

Defer GPU audio, a general 3D renderer, an AI framework and automatic migration of arbitrary FPAS routines to the GPU.
Each needs a separate workload and a cost comparison.

## Rules for each phase

1. Select one workload and its acceptance criteria before implementation.
2. Keep a scalar reference for correctness and performance comparisons.
3. Use existing syntax first. Obtain explicit user approval before changing FPAS syntax or adding a third-party DLL.
4. Review the [namespace policy](../../specs/std-namespaces.md) before publishing a unit. Update its catalogue and the SDK exports together.
5. Add regression tests, an installed SDK example and handbook coverage for each public capability.
6. Follow the [verification procedure](../../pascal/program-structure/bootstrap.md#verify-a-change) on x86-64 Windows and Linux.
7. Record results, untested targets, rejected alternatives and the next decision in the phase report.

Keep the proposal separate from the language specification. Document a feature in the handbook when the implementation passes its checks.
