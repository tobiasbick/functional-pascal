# Phase 10. Geography

Reuse [angles and lengths](units.md), [physical vectors](linear.md) and [numerical methods](numerics.md).
Set separate accuracy targets for distance and bearing before choosing an algorithm.

## 10.1 Coordinates and spherical distances

1. Propose `Std.Geography` for geographic coordinates, bearings and surface distances.
2. Define latitude, longitude, height reference and coordinate reference system. Use named fields to distinguish coordinate order.
3. Validate latitude and document longitude normalization. Specify behavior at the poles and across the antimeridian.
4. Start with a spherical model and explicit radius. Verify zero distance and a quarter circumference on the equator.
5. At the equator, travel from 179° east to 179° west. Verify that the shorter arc has length `π × radius / 90`.
6. Reverse the endpoints. Check the same distance and the opposite initial direction for this equatorial case.

## 10.2 Ellipsoid and geodesics

1. Add an ellipsoid model with named parameters. Record the datum for GPS inputs and reject unsupported frame conversions.
2. Solve the direct problem from start, bearing and distance. Solve the inverse problem from two positions.
3. Compare with [published geodesic test cases](https://geographiclib.sourceforge.io/2009-03/geodesic.html). Include near-antipodal points and undefined bearings.

Report distance and angular errors separately. Document where the spherical approximation exceeds the intended tolerance.
Keep device access, location permissions, map tiles and network services outside the calculation unit.

## 10.3 Acceptance

Provide a portable example with the model, units and coordinate reference system. Keep [reference fixtures](verification.md#maintain-reference-data) offline.
Publish only the verified models and input ranges. Represent an undefined bearing separately from a valid distance.
Pass examples of coordinate order, frame and angle errors to the [compiler decision](dimensions.md).

## 10.4 Measurements and verification (Windows x86-64)

### Implementation

The public facade [Std.Geography](../../pascal/std/geography.md) delegates to three private internal units: `Model`, `Spherical`, and `Geodesic`.
`Geodesic` implements the Karney (2013) 6th-order Clenshaw series, the Astroid near-antipodal solver, and safeguarded Newton iteration.
Unit tests (`geography-tests`) pass `15/15`, and native type-safety tests (`Tests.Native.Units.Geography`) pass `3/3`.
The portable example [geodesic_route.fpas](../../../examples/std/geography/geodesic_route.fpas) runs with the published SDK.

### Offline WGS 84 reference verification

Distance and angular accuracy are reported separately against offline published WGS 84 test cases:

- Karney (2013) Table 4 near-antipodal case: `19,989,832.8276 m`, initial bearing `161.890525°`, final bearing `18.090737°`.
- Flinders Peak to Buninyong: `54,972.271 m`, initial bearing `306.8682°`.
- Pole-to-pole and equatorial antipodal pairs: `20,003,931.4586 m` with `BearingResult.Undefined`.
- Equatorial antimeridian crossing: `222,638.982 m` on WGS 84 versus `222,390.159 m` on Mean Sphere (`248.822 m` spherical error; up to `~20 km` globally).
- `Direct` and `Inverse` round-trip maximum residuals: `1.83e-7 m` in distance and `3.55e-15°` in angle.

### Optimization study

The workload [geography.fpas](../../../benchmarks/std/geography/geography.fpas) keeps deterministic checksum `750388911`.
Direct CRS dispatch in `ToEcefPosition`, `Direct`, and `Inverse` and inline validation removed all calls to:

- `Ellipsoid.Wgs84` (`408,070` allocations eliminated).
- `EllipsoidForSystem` (`136,023` allocations eliminated).
- `ValidateEllipsoid` (`32,044` allocations eliminated).

The changes produced these results on Windows x86-64:

- `ecef_batch` ran `2.45x` faster (`89.65 ms` to `36.62 ms`).
- Total allocations dropped `35.3%` (`1,632,835` to `1,056,687`, `-55.95 MB`).
- ARC time dropped `62.4%` (`3.15%` to `1.65%` of `activeNs`).
- Leaked bytes remained `0`.

### Final benchmark (Windows x86-64)

- Quick mode (`--quick`): `4.30 ms`, `checksum=750388911`.
- Full 5-pair median: SIMD `256.44 ms` versus `FPAS_SIMD=scalar` `256.31 ms`.
- Phase breakdown: `spherical` `77.2 ms`, `geodesic_inverse` `75.6 ms`, `geodesic_direct` `67.2 ms`, `ecef` `36.6 ms`.

### Open items

- Linux x86-64 paired SIMD versus scalar measurements.
- Cross-datum Helmert and grid coordinate frame conversions.
- `Std.Units.Scale.ScaleIrrational` `float128` optimization (`522k` allocations in caller `Angle.ToDegrees()`).
