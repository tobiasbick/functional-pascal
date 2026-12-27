# Phase 12. Decision on compiler support for quantities

Revisit the [first compiler study](performance.md) with evidence from the [library phases](README.md).
Deliver a decision document. Compiler support remains optional. This phase makes no implementation changes.

## 12.1 Identify the remaining problem

1. Collect repeated conversions, invalid combinations, confusing diagnostics and missing result types from real examples.
2. Classify each case as a library gap, a representation cost or a type-system limitation.
3. Compare named routines, [generic records](../../pascal/language/types/generics.md) and compiler-assisted dimension checking on the same cases.
4. Recheck storage and execution costs against the phase 3 baseline. Track compiler optimization opportunities separately.
5. Continue to the type study only if the library cannot express an important rule or callers repeatedly lose a quantity distinction.
6. Otherwise, record a decision to keep the library design and close the study.

## 12.2 Specify the type rules

Represent a dimension in the study as seven signed exponents in a fixed [SI base quantity](https://www.bipm.org/en/measurement-units/si-base-units) order.
Specify exponent bounds and reject overflow during analysis. Start with integer powers.
Track quantity kind separately for equal dimensions with different meanings. Track absolute points separately from differences.

| Expression in mathematical notation | Required outcome |
| --- | --- |
| Length plus length in another unit | Length after conversion to the canonical representation |
| Length plus mass | Error at the incompatible operand |
| Length times length | Area |
| Displacement divided by duration | Velocity with the same vector shape |
| Length divided by length | Dimensionless ratio |
| Force dotted with displacement | Energy |
| Lever arm crossed with force | Torque |
| Energy plus torque | Error despite equal dimensions |
| Temperature minus temperature | Temperature difference |
| Temperature plus temperature | Error in the point model |
| Square root of area | Length for a valid numeric input |

Define how scalar factors, cancellation, roots and intermediate unnamed dimensions work.
Specify when a quantity kind needs an explicit conversion. Do not infer the meaning of a value from its dimension alone.
Keep unit symbols in external text separate from the language grammar.

## 12.3 Map the compiler work

Use the [compiler source map](../../pascal/program-structure/build/compiler-source.md) to estimate the following changes before implementation.

- Define type identity, generic inference, argument matching, equality, constant evaluation and public signatures across units.
- Keep all language checks in the shared parser and semantic driver. Record resolved operations and result types on the checked target.
- Specify cache keys and invalidation for type rules, unit metadata and imported signatures.
- Pass checked operations to lowering. Keep language diagnostics out of IR generation, SSA and backends. Use `FP9001` for broken lowering invariants.
- Check layout, reflection, debugging, C interoperability and array storage before removing compile-time metadata from runtime values.
- For any approved syntax, include the [bootstrap parser](../../pascal/program-structure/build/bootstrap-source.md#frontend), formatter, grammar, tooling and handbook in the same design.

## 12.4 Decide whether to proceed

For each rule, design [compiler tests](../../pascal/program-structure/build/compiler-tests.md) with matching `check` and `build` failures and a successful build.
Include cached checks, cross-unit calls, generic instantiations and exact source locations.
Compare proposed diagnostics and source complexity with the library examples.
Define how a separately approved prototype would compare build time, memory, executable size and generated instructions with the measured baseline.
Label estimates separately from measurements.

Recommend compiler support only if it resolves documented gaps while preserving quantity kinds and checked arithmetic.
If the library meets the requirements, finish with the library design and record the evidence.
Any language extension requires its own approved design. Obtain explicit user approval before changing FPAS syntax.

## 12.5 Collected evidence from phases 1 to 11

Phases 1 through 11 collected the following compiler, runtime, and representation evidence on Windows x86-64.

1. **Quantity kinds and library expressiveness (phases 1, 2, 7, 8):** Named opaque record types enforced `Length` versus `Mass`, `Energy` versus `Torque`, `Temperature` versus `TemperatureDifference`, `Position` versus `Displacement` versus `Direction`, and `Momentum` versus `Energy` at compile time (`FP3008`/`FP3010`) with no syntax changes.
2. **Flat value layouts (phases 2 to 3):** Flattening nested `FrameTransform2`/`FrameTransform3` and computing directly on `float64` components sped up 3D physical vector transforms by `3.23x` to `4.15x` ([performance.md](performance.md#36-phase-32-physical-vector-findings-windows-x86-64)).
3. **Boxed 128-bit numeric intermediates (phases 6 to 7):**
   - Replacing boxed `uint128` arithmetic and record re-allocation in `Std.Math.Random.NextUInt64` cut `13` to `0` allocations per call (`6.67x` faster distribution sampling and `37.2x` fewer total allocations; [statistics.md](statistics.md#64-measurements-and-verification-windows-x86-64)).
   - Replacing boxed `float128` intermediates and per-call `Math.Ulp` in `Std.Physics.*` with hardware `float64` gave a `13.6x` speedup and `6.06x` fewer allocations (`260.4 MB` to `42.34 MB`; [physics.md](physics.md#75-measurements-and-verification-windows-x86-64)).
   - `Std.Units.Scale.ToFloat64` still retains `float128` scaling cost.
4. **Boxed `result of (T, E)` returns (phases 7 to 8):** Checked helpers and streaming calls (`Model.CheckedFloat64`, `CheckedSampleCount`, `ExecuteReal`, `FirFilter.ProcessInterleaved`, and `BiquadFilter.ProcessInterleaved32`) allocate an `88 B` heap wrapper per `result` return.
   Unboxed or stack `result` lowering would remove per-block allocations without changing unit syntax.
5. **Fast array indexing limited to local `var` arrays (phase 8):** Controlled probes in [signal.md](signal.md#85-measurements-and-verification-windows-x86-64) showed local `var` arrays run `26.9x` faster than `var` array parameters (`4.12 ms` vs `110.56 ms`) and `16.8x` faster than record-field arrays (`69.18 ms`).
   Hoisting `Taps` and moving `Delay` to a local `var` sped up 64-tap stereo FIR by `22.15x` (`80.19 ms` to `3.62 ms`).
   Extending fast indexing to `var` array parameters and record fields would remove manual inlining and move-out workarounds.
6. **CoW array cloning on record move-out (phase 8):** Moving an array out of a `var` record (`var Re := Data.Real; Data.Real := []; ... Data.Real := Re;`) triggers a copy-on-write clone on calls `2` through `N` (`29/30` in single-array probes and `25/25` in FIR delay).
   This blocks strict zero-allocation streaming when state lives in a record.
7. **Automatic SIMD vector loops (phases 2, 4, 8):** Fixing three x64 `VectorLoop` register-clobber bugs (`Tests.Native.Numerics.VectorLoops`) enabled a `15.92x` AVX2 speedup on `256x256` dense `Multiply` ([algebra.md](algebra.md#45-measurements-and-verification-windows-x86-64)).
   Scalar-dominated physics and signal loops stay near `1.0x` SIMD versus scalar ([numerics.md](numerics.md#57-measurements-and-verification-windows-x86-64), [physics.md](physics.md#75-measurements-and-verification-windows-x86-64), [signal.md](signal.md#85-measurements-and-verification-windows-x86-64)).
8. **Library ergonomics notes (phases 1 to 8):** Instance methods disallow `var Self`, so mutators use `static` routines taking `var Target` or `var Filter`.
   Exhaustive `enum` and `error` `case` statements forbid `else` (`FP3053`).
9. **Unboxed rational fast path and `var`-parameter helper overhead (phase 9):** Adding an `int64` fast path in `Std.Math.Rational` cut `Normalize128` calls from `19,899` to `2,613`.
   Combined with sparse formula stacks and lazy uncertainty arrays, chemistry allocations fell by `48.5%` (`-107.47 MB`; [chemistry.md](chemistry.md#96-measurements-and-verification-windows-x86-64)).
   Calling `NeumaierStep` with `var` parameters across `87,000` calls added about `14 ms` unprofiled compared to an inline loop.
10. **Coordinate order, frames, and angle scaling (phase 10):** Named `GeographicCoordinate` fields prevented latitude and longitude order swaps.
    Distinct `Units.Angle` and `Units.Length` types rejected bearing and distance swaps at compile time (`Tests.Native.Units.Geography`).
    Runtime `CoordinateReferenceSystem` checks reported `FrameMismatch` and `UnsupportedFrameConversion`; compile-time frame enforcement requires phantom or distinct types.
    Caller `Angle.ToDegrees()` caused `49.4%` (`522k` allocations, `49.85 MB`) of remaining geography benchmark allocations through `Std.Units.Scale.ScaleIrrational` `float128` ([geography.md](geography.md#104-measurements-and-verification-windows-x86-64)).
11. **Epochs, frames, and ODE callback allocations (phase 11):** Distinct `Std.Time.Instant` and `Std.Astronomy.Epoch` types rejected Unix timestamps as astronomical epochs at compile time (`Tests.Native.Units.Astronomy`).
    Runtime `TimeScale` and `CelestialFrame` tags reported `IncompatibleTimeScale` (UTC or UT1 passed to dynamical TT propagators or ERA) and `FrameMismatch` (equatorial versus ecliptic).
    Returning value records and 6-element `array of float64` values in ODE callbacks (`TwoBodyDerivative`, `ShiftEpochSeconds`, `EarthRotationAngle`) dominated remaining astronomy allocations (`1.86M` allocations, `183.4 MB`; [astronomy.md](astronomy.md#114-measurements-and-verification-windows-x86-64)).
