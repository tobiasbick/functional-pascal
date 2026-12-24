# Phase 2. Native storage and automatic SIMD

Use the [phase 1 fixtures](math.md) and [workload measurements](measurements.md) to select one expensive loop.
Optimize ordinary FPAS code first. Keep each experiment independent so that its effect can be measured.

## 2.1 Inspect the existing path

The [native backend](../../pascal/program-structure/native-backend.md#machine-code-stage) can pair adjacent independent `float64` additions, subtractions or multiplications in release builds.
The [native numeric routines](../../pascal/program-structure/native-numerics.md) also provide scalar SSE2 arithmetic for `float32`.
The [array layout](../../pascal/program-structure/native-layout.md#object-kinds) stores each `float32` in four bytes.

1. Trace the selected loop from the [compiler source map](../../pascal/program-structure/compiler-source.md) through SSA to emitted instructions.
2. Count record constructions, copies, bounds checks, conversions, calls and register spills.
3. Compare a record array, separate component arrays and one interleaved primitive array.
4. Include conversion, snapshot and copy costs in each comparison.
5. Choose the simplest representation that removes the measured bottleneck.

Do not infer contiguous component storage from an array of records.
Keep the mathematical component count independent of SIMD width. Three components need no observable fourth value.

## 2.2 Remove unnecessary storage

Start with nonescaping records whose fields contain only primitive numbers.
Keep their components in SSA values across local construction, field reads and inlined arithmetic.
Materialize an ordinary record when an operation requires its address or ownership.
Check calls, returns, closures, debug views, branch merges and values that escape through arrays.

If array storage still dominates, prototype inline elements separately.
Define eligibility, alignment, stride, padding, size limits and initialization before changing the layout.
Preserve value semantics for snapshots, slices, overlapping accesses and writable borrows.
Test equality, hashing, reflection, collection and unwinding. Keep padding out of observable values.

For a layout change, update the compiler, IR verifier, emitter and affected FPAS and bootstrap runtime routines together.
Review [frame and object layout](../../pascal/program-structure/native-compiler.md#frame-and-object-layout)
and [runtime routines](../../pascal/program-structure/compiler-ir.md#runtime-routines).
Check cache invalidation and cross-unit calls. Keep the existing C layout and public calling convention unless separately specified.

## 2.3 Vectorize independent loops

1. Start with counted loops over contiguous primitive arrays and a fixed step of one.
2. Prove the trip count, valid ranges and absence of conflicting reads and writes.
3. Require independent iterations. Exclude unknown calls, observable side effects and loop-carried dependencies.
4. Start with checked addition, subtraction and multiplication. Preserve the order of arithmetic within each element.
5. Form groups of four `float32` values or two `float64` values for SSE2.
6. Use safe unaligned accesses where alignment is unknown. Run the final incomplete group with scalar instructions.
7. Keep the scalar loop when proof fails or the expected saving cannot cover setup costs.

Do not reorder reductions, fuse separate operations or flush subnormal values to zero.
Use the existing scalar fallback when the floating-point environment cannot preserve the required behavior.
For a group that can fail, validate before making its writes visible.
If a check fails, replay that group in scalar order from its original inputs.
Preserve all earlier successful writes and the first failing source location. Otherwise, leave the loop scalar.

## 2.4 Add CPU selection

Use SSE2 as the x86-64 baseline. Keep a scalar reference path in the test harness.
Prototype AVX2 only for loops that still spend significant time in packed arithmetic or data movement.

- Check processor support and operating system support for saving XMM and YMM state before selecting AVX2.
- Keep optional instructions out of startup and baseline paths. Select a routine outside the inner loop.
- Respect the Windows and Linux calling conventions for live registers, spills, stack alignment and calls.
- Test restricted feature sets by disabling optional features in the test harness. Never force unsupported instructions.
- Compare instruction counts, code size and complete workload times against SSE2. Drop the wider path if it adds no measurable benefit.

## 2.5 Verify and decide

| Check | Required evidence |
| --- | --- |
| Correctness | Compare scalar and optimized outputs bit for bit, including both signed zeros, subnormals and rounding boundaries. |
| Failure order | Trigger overflow in each lane and in different operations. Compare the first diagnostic, source span and completed writes. |
| Memory | Exercise empty arrays, offset slices, shared snapshots, short tails, aliasing and extreme index arithmetic. |
| Code generation | Inspect packed instructions for accepted loops and scalar instructions for excluded loops. Test values live across calls. |
| Compiler | Compare clean and cached builds, debug and release execution, compilation time and peak memory. |
| Applications | Repeat the mixer, sprite and transform comparisons on both targets. Report the active CPU path. |

Keep language checks in the shared parser and semantic driver. Report broken lowering invariants as `FP9001`.
If a new language rule becomes necessary, test matching `check` and `build` failures, a successful build and cached checks.

Accept each storage or instruction change separately under the [measurement rules](measurements.md#decision).
List the remaining expensive loops and explain why automatic vectorization cannot handle them.
Use that list to decide whether to start [phase 3](simd.md).

## Outcome

Phase 2 is complete and verified on x86-64 Windows and Linux (WSL2).
The release compiler now ships `Op.FloatSqrt`, `Op.FloatAbs`, whole-program `MXCSR` elision, `GetField` CSE, leaf inlining, `SroaJoins.ThreadConstBranches`, inline scalar `float32` SSE2, and automatic SSE2/AVX2 loop vectorization with runtime `CPUID`/`XGETBV` selection and `FPAS_SIMD` overrides.
Inline record arrays were deferred after Phase 2.1 layout measurements showed contiguous SoA primitive arrays already reach 4.17× higher throughput above LLC without ABI blast radius.
See [native SIMD and loop vectorization](../../pascal/program-structure/native-vector-loops.md) and [results.md](results.md).
