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

## 3.5 Phase 3.1 scalar findings (Windows x86-64)

Measured with [units.fpas](../../../benchmarks/std/units/units.fpas) across `1,000,000` elements over `5` alternating release iterations after warm-up.
The uncached release build took `1622 ms` and produced a `674,836`-byte executable.
The full checksum is `3020215`, and the `--quick` checksum is `267496`.

### Memory and allocations

- `array of float64` stores `8` bytes per element with zero per-element heap allocations.
- `array of Std.Units.Length` stores an `8`-byte reference slot plus an `88`-byte ARC-managed record (`80`-byte `ObjectHeader` plus `8`-byte `float64` field).
  Each element uses `96` bytes (`12.0x` the raw array size).
- The profiled run recorded `13,004,132` managed allocations, `1,507,716,384` cumulative allocated bytes, `500,219,751` peak managed heap bytes, and `551,452,672` peak RSS bytes.
  ARC accounted for `42.9%` of wall time.

### Timing and vectorization

`FromMeters`, `ToMeters`, `Scale`, and `Add` inlined completely (`0` calls in the profile call graph).
Heap-boxing and lost automatic loop vectorization dominate execution time.

| Phase | SIMD (ms) | Scalar (ms) | Comparison |
| --- | --- | --- | --- |
| `raw_add` | `0.624` | `2.950` | `4.73x` SIMD gain |
| `raw_single_pass` | `9.218` | `13.217` | `1.43x` SIMD gain |
| `raw_repeated_4` | `3.170` | `21.359` | `6.74x` SIMD gain |
| `typed_single_pass` | `838.834` | `802.652` | `0%` SIMD gain |
| `typed_repeated_4` | `4405.934` | `4316.952` | `0%` SIMD gain (`~1,390x` slower than `raw_repeated_4` under SIMD; `~202x` slower under scalar) |

A packed round-trip (`pack_to_raw` `19.789 ms`, `raw_repeated_4` `3.170 ms`, and `unpack_to_typed` `424.204 ms`, totaling `447.2 ms`) pays off at `1` scale-and-add pass (`~1.8x` faster).
At `4` passes, the packed path is `~9.4x` to `9.9x` faster than `typed_repeated_4`.

### Responsible components and storage decision

- Responsible components: heap-boxed `array of Record` layout in [frame and object layout](../../pascal/program-structure/compiler/native-layout.md) and the x64 loop vectorizer in [native SIMD and loop vectorization](../../pascal/program-structure/compiler/native-vector-loops.md).
- Storage decision: retain nominal records for scalar `Std.Units` APIs.
  Use contiguous `array of float64` buffers behind typed containers and matrices for bulk numerical storage in Phases 2 to 8.
  Evaluate unboxed inline value-record arrays in [phase 12](dimensions.md) and leave the compiler unchanged.
- Open work: paired Linux measurements for Phase 3.1 remain open.

## 3.6 Phase 3.2 physical vector findings (Windows x86-64)

Measured with [vectors.fpas](../../../benchmarks/std/units/vectors.fpas) on `windows-x86_64` on commit `27102dac3` after both Phase 3.2 fixes below.
The uncached release build took `2957 ms` and produced a `915,476`-byte executable.
The `1,000,000`-element checksum is `158684`, and the `--quick` checksum is `13416`.
Timings report medians from `5` alternating paired SIMD and `FPAS_SIMD=scalar` runs after warm-up.

### Single-pass timing and vectorization

Each single pass applies one translation to `1,000,000` positions and one rotation to `1,000,000` velocities (`trans + rot`).

| Dimension | Layout | SIMD total (ms) | Breakdown / Scalar | SIMD gain | vs SoA |
| --- | --- | --- | --- | --- | --- |
| 2D | SoA (`array of float64`) | `2.323` | `trans 1.069`, `rot 1.251`; scalar `10.977` | `4.73x` | `1.0x` |
| 2D | Flat `Std.Units.Vectors` | `1098.067` | `trans 416.071`, `rot 681.995` | `1.00x` | `473x` slower |
| 2D | `Linear.Vector2` wrapper | `2707.787` | — | `1.00x` | `1,166x` slower |
| 2D | Typed component record | `4099.502` | — | `0.99x` | `1,765x` slower |
| 3D | SoA (`array of float64`) | `6.349` | `trans 1.445`, `rot 4.872`; scalar `29.886` | `4.71x` | `1.0x` |
| 3D | Flat `Std.Units.Vectors` | `1276.055` | `trans 488.238`, `rot 787.817` | `1.00x` | `201x` slower |
| 3D | `Linear.Vector3` wrapper | `2675.203` | — | `1.00x` | `421x` slower |
| 3D | Typed component record | `4921.652` | — | `1.00x` | `775x` slower |

### Repeated rotations and pack/unpack break-even

The packed path packs flat vectors into reusable SoA buffers, runs `k` SoA rotations, and unpacks back into flat records.
About `91%` to `94%` of packed round-trip time goes to record allocation in `unpack`.

| Dimension | Phase | SIMD (ms) | Comparison |
| --- | --- | --- | --- |
| 2D | `soa_rot2_4` | `4.091` | `5.89x` SIMD vs scalar `24.112 ms`; `790x` faster than `flat_rot2_4` (`3231.691 ms`) |
| 2D | `pack2` / `unpack2` | `28.356` / `424.057` | `packed_rot2_1` `453.717 ms` (`1.50x` faster than `flat_rot2` `681.995 ms` at `k = 1`) |
| 2D | `packed_rot2_4` | `456.959` | `7.07x` faster than `flat_rot2_4` (`3231.691 ms` at `k = 4`) |
| 3D | `soa_rot3_4` | `18.784` | `4.79x` SIMD vs scalar `89.897 ms`; `200x` faster than `flat_rot3_4` (`3766.430 ms`) |
| 3D | `pack3` / `unpack3` | `30.305` / `495.977` | `packed_rot3_1` `531.088 ms` (`1.48x` faster than `flat_rot3` `787.817 ms` at `k = 1`) |
| 3D | `packed_rot3_4` | `545.048` | `6.91x` faster than `flat_rot3_4` (`3766.430 ms` at `k = 4`) |

### Memory and allocations

Stored sizes below include the `80`-byte `ObjectHeader` and `8`-byte array reference slot, verified against `profile.json`.

| Layout | 2D bytes/elem | 3D bytes/elem | Heap allocs/elem (2D / 3D) |
| --- | --- | --- | --- |
| SoA (`array of float64`) | `16 B` (`1.00x`) | `24 B` (`1.00x`) | `0` / `0` |
| Flat `Std.Units.Vectors` | `104 B` (`6.50x`) | `112 B` (`4.67x`) | `1` / `1` |
| `Linear.Vector2` / `Vector3` wrapper | `192 B` (`12.00x`) | `200 B` (`8.33x`) | `2` / `2` |
| Typed component record | `280 B` (`17.50x`) | `376 B` (`15.67x`) | `3` / `4` |

The full profiled `1,000,000`-element run took `96.49 s` wall time (down from `123.89 s` before the fix).
ARC accounted for `40.60%` of wall time (`39.17 s`).
The runtime recorded `62,013,635` managed allocations (`7.59 GB` cumulative, down `6,000,089` allocations and `0.62 GB`), `1.23 GB` peak managed heap, and `1.35 GB` peak RSS.

### Engineering findings fixed

1. Direct component arithmetic in [spatial.fpas](../../../src/fpas/std/units/vectors/spatial.fpas): `Position3.Translate` and `Rotation3.ApplyVelocity` previously called `ToVector`, `FromVector`, `Linear.Add3`, and `QuatRotateVec3`.
   Each call allocated a temporary `Vector3` (`104 B`).
   Direct component arithmetic and a flat `FrameTransform3` removed `6,000,000` temporary allocations.
   This fix sped up `flat_trans3` (`1967.496 ms` to `488.238 ms`, `4.03x`), `flat_rot3` (`2181.071 ms` to `787.817 ms`, `2.77x`), `flat_pass3` (`4123.703 ms` to `1276.055 ms`, `3.23x`), and `flat_rot3_4` (`15644.453 ms` to `3766.430 ms`, `4.15x`).
2. AVX2 and SSE2 loop vectorizer register-clobber fix in [vectorloop.fpas](../../../src/fpas/compiler/compiler/backend/x64/machine/vectorloop.fpas) (`EmitVectorKernel`): a spilled binary node (`Node.Reg < 0`) with two spilled children previously loaded both operands into `YMM4` or `XMM4` and clobbered the left operand.
   The updated emitter preserves both operands, and [vectorloops.fpas](../../../tests/native/numerics/vectorloops.fpas) (`Tests.Native.Numerics.VectorLoops`) verifies the fix.

### Combined Phase 3 storage decision

- Retain flat [Std.Units.Vectors](../../pascal/std/units/vectors.md) records for single physical vector values and public API boundaries.
- Use contiguous SoA `array of float64` buffers inside typed bulk collections and matrices for Phases 4 to 8.
  This removes per-element heap allocation and ARC overhead and unlocks `4.5x` to `5.9x` AVX2 speedups.
- Focus [phase 12](dimensions.md) on unboxed inline value-record arrays.
- Open work: paired Linux measurements for Phases 3.1 and 3.2 remain open.
