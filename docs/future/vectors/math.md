# Phase 1. Linear algebra

Start after the [reference measurements](measurements.md). Provide a scalar implementation that later phases can test against.
Use ordinary FPAS records and named routines. Keep the unit independent of games, devices and CPU features.

## 1.1 Fix the conventions

1. Evaluate `Std.Math.Linear` as the single public unit under [Std.Math](../../pascal/std/math.md).
2. Compare `float32` and `float64` for rotations, translations, graphics buffers and [physical vectors](../science/linear.md).
3. Start with `float32` components for the experiment. Record the error budget for each workload before choosing the public precision.
4. Choose one initial precision. Specify intermediate precision, rounding points and explicit conversions to scalar math routines.
5. Use radians, right-handed 3D coordinates and column vectors. Let `A * B` in mathematical notation apply B first.
6. Describe matrix entries by row and column. Specify storage order separately for each external buffer.
7. Keep the [pixel coordinate system](../../pascal/std/graphics/coordinates.md) explicit at the drawing boundary.

Use named operations throughout this phase. Mathematical notation in the design does not add FPAS operators.
Keep existing integer positions, tick velocities and camera rounding in game code.

## 1.2 Implement vectors

| Type | Operations | First check |
| --- | --- | --- |
| `Vector2` | Add, subtract, scale, dot product, length, normalize and interpolate | The vector (3, 4) has length 5. |
| `Vector3` | The same operations and a cross product | The cross product of the positive X and Y axes points along positive Z. |
| `Vector4` | Component arithmetic, dot product and homogeneous coordinates | Translation affects a point with W equal to 1 and leaves a direction with W equal to 0 unchanged. |

Use scaled length calculations to avoid unnecessary intermediate overflow and underflow.
Return `None` for normalization of a zero vector. Specify whether interpolation permits extrapolation.
Preserve checked arithmetic for results outside the component range.
Test signed zero, very small components, mixed magnitudes and both interpolation endpoints.

## 1.3 Implement matrices

1. Add identity, transpose, composition and application to vectors for `Matrix3` and `Matrix4`.
2. Use `Matrix3` for 2D homogeneous transforms and `Matrix4` for 3D homogeneous transforms.
3. Separate point and direction operations. Define the result when a perspective divide has zero W.
4. Add translation, rotation and scaling. Check a rotation followed by a translation against the reverse order.
5. Add inversion with an explicit singular result. Document the conditioning test before accepting nearly singular inputs.
6. Test identity, reflections, nonuniform scaling, singular matrices and round trips through an inverse.

Defer projection helpers until a renderer defines the view direction, depth range and viewport convention.

## 1.4 Implement rotations

Represent a `Quaternion` with X, Y, Z and scalar W. Use the same composition order as the matrices.
Define the identity, axis-angle construction, normalization, conjugation, composition, vector rotation and conversion to a matrix.
Reject a zero rotation axis when the operation requires a direction. Reject normalization of a zero quaternion.
Specify shortest-arc interpolation and its limit for nearly equal rotations.

Compare rotated basis vectors with matrix results. Check that opposite quaternion signs represent the same rotation.
Measure drift over repeated compositions. Document when callers must normalize.

## 1.5 Verify integration

- Add unit tests under `tests/fpas/` and a portable example under `examples/std/math/`.
- Use known answers for axes and integer-valued transforms. Use independent high-precision references for nontrivial rotations.
- Define absolute error near zero and relative error elsewhere. Freeze the limits before measuring the candidate.
- Exercise a fixed collection of moving points. Convert to pixels once at the boundary.
- Check that existing physics and graphics tests retain their exact results.
- Measure individual values and batches. Report temporary allocations, array footprint and time per transformed point.

Finish when the scalar API, conventions, failure cases and reference fixtures agree on both targets.
Pass the largest measured costs to [phase 2](compiler.md). Keep the scalar routines available for differential tests.

## Outcome

Phase 1 is complete and verified on x86-64 Windows and Linux (WSL2). `Std.Math.Linear` ships with `float64` precision (`Vector2`, `Vector3`, `Vector4`, `Matrix3`, `Matrix4`, `Quaternion`, 80 routines), 34 unit tests, a portable example, the `math-linear` benchmark and [handbook coverage](../../pascal/std/math.md).
See [results.md](results.md) for verified timings on both targets.
