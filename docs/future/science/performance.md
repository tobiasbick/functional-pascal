# Phase 3. Performance and first compiler study

Collect measurements during [phase 1](units.md) and [phase 2](linear.md). Review both sets before choosing storage for [general linear algebra](algebra.md).
Use the [benchmark suite](../../pascal/program-structure/cli/benchmarks.md) and the [verification rules](verification.md).

## 3.1 Scalar quantities in phase 1

1. Prepare one million deterministic lengths in meters. Include values near zero and values at different scales.
2. Store the same values in an `array of float64` and an array of nominal `Length` records.
3. Scale each length by the same positive factor. Add a second array of lengths in a separate pass.
4. Use the same operation order and equivalent range checks. Keep parsing and display outside both loops.
5. Check every output against the scalar calculation outside the timed region. Test overflow separately at the first, middle and last element.
6. Measure construction, conversion to contiguous scalars, repeated calculation and conversion back separately. Include the total time for a single pass.

## 3.2 Physical vectors in phase 2

Run the same comparison with one million 2D and 3D vectors. Use one translation of positions and one rotation of velocities.
Compare typed component records, typed wrappers around [fixed-size vectors](../../pascal/std/math/linear.md) and a separate contiguous array per component.
Keep the coordinate frame, precision, arithmetic order and input values fixed. Check direction, magnitude and drift.
Measure the cost of packing and unpacking for one operation and for a sequence that reuses the same buffers.

## 3.3 Compare the results

- Use paired release runs on Windows and Linux. Alternate the order after warm-up. Record the median and spread for each case.
- Record elapsed time, peak memory, bytes per stored value, allocation count and allocated bytes. Separate setup from repeated work.
- Measure compiler time and peak compiler memory separately from program execution. Record executable size.
- Compare [automatic SIMD and scalar mode](../../pascal/program-structure/compiler/native-vector-loops.md#runtime-cpu-selection) on the same machine.
- Inspect generated instructions and runtime conditions for vectorization. Report unknown execution paths explicitly.
- Keep raw results in `.temp-data/`. Include compiler revision, target, workload, repetition count and measurement method in the report.

## 3.4 Decide what needs further work

| Finding | Decision to record |
| --- | --- |
| The typed layout meets the workload's time and memory limits. | Retain it and document the measured limits. |
| Packing pays for itself only after repeated operations. | Report the break-even point and evaluate reusable buffers behind the typed API. |
| Allocation, calls or missed vectorization dominate. | Isolate the smallest example and identify the responsible library or compiler component. |
| Callers can mix incompatible quantities or lose quantity kinds. | Compare named routines and generic records. Record which errors remain possible and where diagnostics appear. |

Set the time and memory limits for each workload before measuring. If results overlap, report the uncertainty and avoid a layout change on timing alone.
Deliver a storage recommendation and a list of unresolved examples for [phase 12](dimensions.md).
Keep performance findings separate from proposals for new type rules. This study makes no compiler or syntax changes.
