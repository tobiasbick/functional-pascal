# Phase 11. Astronomy

Propose `Std.Astronomy` for coordinate conversions and bounded orbital calculations.
Use [Std.Time](../../pascal/std/time.md) as the host time interface. Label the astronomical time scale and epoch explicitly.

Reuse [physical vectors](linear.md), [numerical solvers](numerics.md) and [gravity](physics.md#72-mechanics-and-gravity).

## 11.1 Frames and time scales

1. Select the first coordinate frames, origin, axis orientation and angle convention. Define the valid epoch range.
2. Specify conversions between supported time scales. Identify any required leap-second or Earth rotation tables and their validity intervals.
3. Reject dates outside the supported data range. Keep a Unix timestamp distinct from a dynamical time argument.
4. Start with Cartesian and spherical coordinates. Test axes, longitude wraparound and the undefined direction at the origin.
5. Compare coordinate conversions with [IAU SOFA](https://www.iausofa.org/) reference cases.

## 11.2 Orbital calculations

1. Add a two-body orbit using the gravitational parameter and an explicit initial state. Verify a circular orbit after one period.
2. Check position and velocity at a quarter period. Measure drift as the time step decreases.
3. Compare selected positions with [JPL Horizons](https://ssd.jpl.nasa.gov/horizons/) using the same epoch, observer, center, frame and correction settings.

Record model differences separately from numerical error. A two-body model omits perturbations that a reference ephemeris can include.
Keep comparisons reproducible with dated local fixtures under the [data rules](verification.md#maintain-reference-data).

## 11.3 Acceptance

Provide a portable example with its epoch, time scale, frame and expected position. Specify angular, position and velocity tolerances separately.
Publish the verified epoch range and precision. Keep optional large tables separate from small calculation routines.
Report missing or expired data and ambiguous coordinates explicitly. Test both ends of each validity interval.
Pass examples of epoch and frame errors to the [compiler decision](dimensions.md).

## 11.4 Measurements and verification (Windows x86-64)

### Implementation

The public facade [Std.Astronomy](../../pascal/std/astronomy.md) delegates to four private internal units: `Model`, `TimeScales`, `Frames`, and `Orbit`.
The embedded IERS Bulletin C leap-second table covers the half-open UTC interval `1972-01-01` to `2027-06-28`.
Unit tests (`astronomy-tests`) pass `15/15`, and native type-safety tests (`Tests.Native.Units.Astronomy`) pass `3/3`.
The portable example [orbit_ephemeris.fpas](../../../examples/std/astronomy/orbit_ephemeris.fpas) runs with the published SDK.

### Reference and tolerance verification

Angular, position, and velocity errors are reported separately, and model assumptions remain separate from numerical error:

- IAU SOFA `iauEra00(2400000.5, 54388.0)` matches `0.4022837240028158 rad` within `1e-13 rad`.
- `iauC2s` and `iauS2c` checks cover cardinal axes, exact poles (`DirectionResult.Pole`), and the undefined origin (`DirectionResult.Origin`).
- Both leap-second validity ends pass: `1971-12-31` returns `EpochBeforeValidityRange`, `1972-01-01` returns `10 s`, `2027-06-27` returns `37 s`, and `2027-06-28` returns `LeapSecondTableExpired`.
- Exact transitions (`1972-07-01`, `1999-01-01`, `2017-01-01`) pass after fixing `TaiToUtc` `float64` threshold rounding.
- Circular LEO orbit (`r = 6,778,137 m`, `T = 5,553.624 s`): quarter-period error is `1.02e-9 m` and `2.36e-12 m/s`.
- Circular LEO full-period closure error is `1.37e-8 m` and `1.55e-11 m/s`, with RK4 `O(h^4)` convergence across `64` to `512` steps.
- JPL Standish J2000 Earth–Moon Barycenter (`EclipticJ2000` `(-0.177171, +0.967214, ~0) AU`) 90-day numerical error versus analytic Kepler is `0.95 m` for `RK4(360)` (`dE/E = 2.58e-13`) and `0.24 m` for `RK45` (`dE/E = 5.13e-13`).
- Two-body gravity omits planetary perturbations and Earth–Moon separation; those model differences stay separate from solver error.

### Optimization study

The workload [astronomy.fpas](../../../benchmarks/std/astronomy/astronomy.fpas) keeps deterministic checksum `995911959`.
Four changes targeted the measured hotspots: binary-search `LeapSecondsAtUtc`, precomputed obliquity, direct `Position3`/`Velocity3` rotations, and a `TwoBodyDerivative` fast path.

- `Math.Floor` calls dropped from `1,392,010` to `10`.
- `LeapSecondsAtUtc` ran `5.81x` faster (`544.7 ms` to `93.8 ms`).
- `TwoBodyDerivative` ran `3.16x` faster (`369.1 ms` to `116.9 ms`).
- `RotateAroundZ` array allocations dropped from `24,000` to `0`.
- Profiled `wallNs` dropped `35.6%`, and unprofiled median dropped from `354.11 ms` to `326.60 ms`.
- Leaked bytes remained `0`.

### Final benchmark (Windows x86-64)

- Quick mode (`--quick`): `6.72 ms`, `checksum=995911959`.
- Full 5-pair median: SIMD `326.60 ms` versus `FPAS_SIMD=scalar` `325.53 ms`.

### Open items

- Linux x86-64 paired SIMD versus scalar measurements.
- IAU 2006/2000A precession-nutation matrices.
- External IERS EOP and leap-second table loaders.
- JPL DE440 binary ephemeris readers.
