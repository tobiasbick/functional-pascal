# Native SIMD and loop vectorization

The x86-64 release backend uses SSE2 as its baseline and can select AVX2 for eligible counted loops at run time.
Debug builds keep scalar instructions for every floating-point operation.

## Inline scalar `float32` and `float64`

The [binary floating-point encoder](../../../../src/fpas/compiler/compiler/backend/x64/machine/floats.fpas) emits inline SSE2 instructions for `float64` and `float32` arithmetic and comparisons.
The [conversion encoder](../../../../src/fpas/compiler/compiler/backend/x64/machine/conversions.fpas) handles integers through 64 bits and both float types.
It uses `CVTSI2SS` or `CVTSI2SD` to round directly to the target width.
It clears XMM0 before the conversion so that the upper lanes do not depend on the previous result.
FPAS and [FPASM](fpasm.md#checked-numeric-conversions) share this path.
FPASM checks nonfinite arithmetic results at the boundary and uses ordered comparisons for all six predicates.
For unsigned values above the signed limit, it halves the input and preserves discarded bits for rounding.
It doubles the rounded result exactly.
For an integer target, it converts back to binary64 and compares with the input before it checks the target range.
This rejects fractions, NaN and infinity and accepts the minimum signed 64-bit integer.
Nonfinite results jump to cold failure stubs that report `FP5101` at the exact source line.
`Op.FloatSqrt` emits `SQRTSD` and traps nonfinite results through the `FP5206` domain stub. `Op.FloatAbs` clears the sign bit with `BTR`.
When an executable has no reachable foreign C calls, C callbacks, custom runtime entries, or relocatable object output, the encoder relies on the startup `MXCSR`.
It omits per-instruction `MXCSR` save and restore in that case.

## Paired `float64` operations

In release builds, the [x64 emitter](../../../../src/fpas/compiler/compiler/backend/x64/machine/emit.fpas) can combine two adjacent, independent `float64` operations in one basic block.
Both operations must use the same operator (`+`, `-`, or `*`).
The encoder emits SSE2 `ADDPD`, `SUBPD`, or `MULPD`, checks each lane in source order, and reports the first overflow.
The [paired arithmetic fixture](../../../../tests/native/numerics/float64_pairs.fpas) checks rounding, subnormal results, dependencies, live values across conversions, and overflow in either lane.

## Automatic loop vectorization

The [loop vectorizer](../../../../src/fpas/compiler/compiler/backend/x64/machine/vectorloop.fpas) accelerates counted `for` loops and top-tested `while` loops over contiguous `array of float64` and `array of float32` storage.
Supported bodies include `+`, `-`, `*`, unary negation, `FloatAbs`, `float32` to `float64` widening loads (`CVTPS2PD` / `VCVTPS2PD`), loop-invariant scalar broadcasts, and constant index offsets (`I + Off`, `I - Off`).

Before entering the vectorized loop, emitted guards verify all of the following conditions in O(1) time:

- The runtime SIMD mode permits vector execution.
- `MXCSR` matches the FPAS default rounding and exception state when `NeedsFloatEnvironment` is active.
- The destination array is exclusively owned (`Exclusive` set, single strong hold, no weak observers, no deferred drops).
- Every source and destination range stays within bounds without index overflow.
- No loop-carried aliasing exists between source and destination arrays.

Each vector iteration validates finiteness of every lane before storing results.
If any lane overflows or becomes nonfinite, control transfers to the scalar loop header to replay that group in exact scalar order.
Earlier writes remain visible and the runtime reports the exact first failing source line.
Unaligned loads and stores handle arbitrary slice offsets. Trailing elements run on the scalar loop.

## Runtime CPU selection

Startup never executes AVX or AVX2 instructions.
The first automatic loop or [FPASM variant](fpasm.md#cpu-variants) that needs optional features runs the shared [CPU probe](../../../../src/fpas/compiler/compiler/backend/x64/machine/cpu.fpas).
The probe preserves live arguments. It caches the result in `TaskStateSimd` in the [task state](native-layout.md#heap-and-task-state).

The probe checks `CPUID` leaf 1 for `POPCNT`, `XSAVE`, `OSXSAVE`, `AVX` and `FMA`.
It runs `XGETBV(0)` only when all three of `XSAVE`, `OSXSAVE` and `AVX` are present.
Both AVX2 and FMA require enabled XMM and YMM state.
The probe checks the maximum leaf before reading AVX2 and BMI1 from leaf 7 or LZCNT from extended leaf `0x80000001`.
AVX2 loops execute `VZEROUPPER` on every exit edge.

[Process initialization](../../../../src/fpas/runtime/native/runtime/process.fpas) reads `FPAS_SIMD` once.
Set it before you start the program to restrict selection for testing.

| Value | Automatic loops | FPASM |
| --- | --- | --- |
| Unset | AVX2 when available, otherwise SSE2 | Most specific supported body |
| `sse2` | SSE2 with two `float64` or four `float32` lanes | Baseline body |
| `scalar` | Scalar loop | Baseline body |

The two forced modes skip the probe. An explicit baseline can still use [16-byte vectors](fpasm.md#byte-vectors).
No mode enables an instruction the CPU or OS cannot support.

## Verification

- [Vector loop emitter](../../../../src/fpas/compiler/compiler/backend/x64/machine/vectorloop.fpas)
- [Vector loop conformance driver](../../../../tests/native/numerics/vectorloops.fpas)
- [Vector loop test program](../../../../tests/native/numerics/vector_loops_program.fpas)
- [Paired `float64` arithmetic fixture](../../../../tests/native/numerics/float64_pairs.fpas)
