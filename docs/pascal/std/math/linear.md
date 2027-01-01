# Std.Math.Linear

Import `Std.Math.Linear` as `L`. The unit provides `float64` vectors, 3x3 and 4x4 matrices, and quaternions for 2D and 3D transforms.
Angles use radians. 3D coordinates are right-handed. Matrices and quaternions apply the right operand before the left operand.
Use [Std.Math.Linear.Dense](linear/dense.md) for runtime-sized vectors, rectangular matrices, and dense linear solvers.
Use [Std.Math.Linear.Sparse](linear/sparse.md) for compressed sparse rows and products with dense vectors.

```pascal run
program LinearDemo;

uses Std.Console as Console;
uses Std.Math as Math;
uses Std.Math.Linear as L;

begin
  const Transform: L.Matrix3 := L.Mat3Multiply(
    L.Mat3Translation2(L.Vec2(10.0, -4.0)),
    L.Mat3Rotation2(Math.Pi / 2.0)
  );
  const Moved: L.Vector2 := L.Mat3TransformPoint2(Transform, L.Vec2(1.0, 0.0)).Unwrap();
  const Spin: L.Quaternion := L.QuatFromAxisAngle(L.Vec3UnitZ(), Math.Pi / 2.0).Unwrap();
  const Spun: L.Vector3 := L.QuatRotateVec3(Spin, L.Vec3(1.0, 2.0, 0.0));
  Console.WriteLn($'({Moved.X:F1}, {Moved.Y:F1}) ({Spun.X:F1}, {Spun.Y:F1}, {Spun.Z:F1})');
end;

end program;

```

```text stdout
(10.0, -3.0) (-2.0, 1.0, 0.0)
```

## Types and conventions

| Type | Fields | Meaning |
| --- | --- | --- |
| `Vector2` | `X`, `Y` | Finite 2D vector or point with `float64` components |
| `Vector3` | `X`, `Y`, `Z` | Finite 3D vector or point with `float64` components |
| `Vector4` | `X`, `Y`, `Z`, `W` | Finite 4D vector or homogeneous 3D coordinate |
| `Matrix3` | `M00` through `M22` | 3x3 matrix named by row and column (`M<row><col>`) |
| `Matrix4` | `M00` through `M33` | 4x4 matrix named by row and column (`M<row><col>`) |
| `Quaternion` | `X`, `Y`, `Z`, `W` | 3D rotation quaternion with scalar part `W` |

- All routines use named operations. The unit adds no operators or syntax.
- `Cross3(Vec3UnitX(), Vec3UnitY())` equals `Vec3UnitZ()`.
- Keep pixel rounding and integer physics ticks outside this unit at the game boundary.
- The [finite real arithmetic limits](../math.md) apply to all components and intermediate values.

## Vector2 routines

| Operation | Behavior |
| --- | --- |
| `Vec2(X, Y)`, `Vec2Zero()`, `Vec2UnitX()`, `Vec2UnitY()` | Construct vectors and basis vectors |
| `Add2(Left, Right)`, `Subtract2(Left, Right)`, `Negate2(V)`, `Scale2(V, Factor)` | Component-wise arithmetic |
| `Dot2(Left, Right)` | Dot product |
| `LengthSquared2(V)`, `Length2(V)`, `Distance2(Left, Right)` | Squared length, scaled Euclidean length, and distance |
| `Normalize2(V)` | Unit vector, or `None` when `V` is zero |
| `Lerp2(Start, Finish, Weight)` | Linear interpolation for `Weight` in `[0, 1]` |

## Vector3 routines

| Operation | Behavior |
| --- | --- |
| `Vec3(X, Y, Z)`, `Vec3Zero()`, `Vec3UnitX()`, `Vec3UnitY()`, `Vec3UnitZ()` | Construct vectors and basis vectors |
| `Add3(Left, Right)`, `Subtract3(Left, Right)`, `Negate3(V)`, `Scale3(V, Factor)` | Component-wise arithmetic |
| `Dot3(Left, Right)`, `Cross3(Left, Right)` | Dot product and right-handed cross product |
| `LengthSquared3(V)`, `Length3(V)`, `Distance3(Left, Right)` | Squared length, scaled Euclidean length, and distance |
| `Normalize3(V)` | Unit vector, or `None` when `V` is zero |
| `Lerp3(Start, Finish, Weight)` | Linear interpolation for `Weight` in `[0, 1]` |

## Vector4 routines

| Operation | Behavior |
| --- | --- |
| `Vec4(X, Y, Z, W)`, `Vec4Zero()` | Construct 4D vectors |
| `Vec4FromPoint3(P)`, `Vec4FromDirection3(D)` | Lift a 3D point (`W = 1`) or direction (`W = 0`) |
| `Add4(Left, Right)`, `Subtract4(Left, Right)`, `Negate4(V)`, `Scale4(V, Factor)` | Component-wise arithmetic |
| `Dot4(Left, Right)` | Dot product |
| `LengthSquared4(V)`, `Length4(V)`, `Distance4(Left, Right)` | Squared length, scaled Euclidean length, and distance |
| `Normalize4(V)` | Unit vector, or `None` when `V` is zero |
| `Lerp4(Start, Finish, Weight)` | Linear interpolation for `Weight` in `[0, 1]` |

## Matrix3 routines

| Operation | Behavior |
| --- | --- |
| `Mat3Identity()` | 3x3 identity matrix |
| `Mat3Translation2(Offset)` | 2D homogeneous translation |
| `Mat3Rotation2(Angle)` | 2D counterclockwise rotation in radians |
| `Mat3Scale2(Factors)` | 2D homogeneous scaling |
| `Mat3Transpose(M)` | Matrix transpose |
| `Mat3Multiply(Left, Right)` | Product that applies `Right` before `Left` |
| `Mat3Determinant(M)` | Determinant |
| `Mat3Inverse(M)` | Inverse, or `None` when the scaled matrix is singular |
| `Mat3TransformVec3(M, V)` | Column-vector product |
| `Mat3TransformPoint2(M, P)` | Homogeneous point transform (`W = 1`), or `None` when `W = 0` |
| `Mat3TransformDirection2(M, D)` | Direction transform (`W = 0`) using the upper-left 2x2 submatrix |

## Matrix4 routines

| Operation | Behavior |
| --- | --- |
| `Mat4Identity()` | 4x4 identity matrix |
| `Mat4Translation3(Offset)` | 3D homogeneous translation |
| `Mat4RotationX(Angle)`, `Mat4RotationY(Angle)`, `Mat4RotationZ(Angle)` | Right-handed axis rotations in radians |
| `Mat4RotationAxis(Axis, Angle)` | Rotation around `Axis`, or `None` when `Axis` is zero |
| `Mat4Scale3(Factors)` | 3D homogeneous scaling |
| `Mat4Transpose(M)` | Matrix transpose |
| `Mat4Multiply(Left, Right)` | Product that applies `Right` before `Left` |
| `Mat4Determinant(M)` | Determinant |
| `Mat4Inverse(M)` | Inverse, or `None` when the scaled matrix is singular |
| `Mat4TransformVec4(M, V)` | Column-vector product |
| `Mat4TransformPoint3(M, P)` | Homogeneous point transform (`W = 1`), or `None` when `W = 0` |
| `Mat4TransformDirection3(M, D)` | Direction transform (`W = 0`) using the upper-left 3x3 submatrix |

## Quaternion routines

| Operation | Behavior |
| --- | --- |
| `Quat(X, Y, Z, W)`, `QuatIdentity()` | Construct quaternions and the identity rotation `(0, 0, 0, 1)` |
| `QuatFromAxisAngle(Axis, Angle)` | Unit rotation from `Axis` and `Angle` in radians, or `None` when `Axis` is zero |
| `QuatDot(Left, Right)`, `QuatLength(Q)` | Dot product and scaled Euclidean norm |
| `QuatNormalize(Q)` | Unit quaternion, or `None` when `Q` is zero |
| `QuatConjugate(Q)` | Inverse rotation for a unit quaternion |
| `QuatMultiply(Left, Right)` | Hamilton product applying `Right` before `Left` |
| `QuatRotateVec3(Q, V)` | Rotate `V` by unit quaternion `Q` |
| `QuatToMat4(Q)` | Convert unit quaternion `Q` to a 4x4 right-handed rotation matrix |
| `QuatSlerp(Start, Finish, Weight)` | Shortest-arc interpolation for `Weight` in `[0, 1]`, or `None` if an input is zero |

## Edge and failure rules

- `Normalize2`, `Normalize3`, `Normalize4`, and `QuatNormalize` return `None` for zero inputs, including signed zeros.
- All length and normalization routines scale components by the largest absolute entry to prevent unnecessary overflow or underflow.
- `Lerp2`, `Lerp3`, `Lerp4`, and `QuatSlerp` require `0.0 <= Weight <= 1.0`. Extrapolation is not permitted.
- `Mat3Inverse` and `Mat4Inverse` divide entries by the largest absolute entry before computing the determinant. They return `None` when the matrix is zero or when the scaled determinant has magnitude at most `1.0e-12`.
- `Mat3TransformPoint2` and `Mat4TransformPoint3` return `None` when the homogeneous output component `W` equals `0.0`.
- `QuatRotateVec3` and `QuatToMat4` expect unit quaternions. Call `QuatNormalize` periodically after repeated compositions to remove rounding drift.
- `QuatSlerp` negates `Finish` when the dot product is negative to follow the shortest arc. When the normalized dot product exceeds `0.999999`, it uses normalized linear interpolation.
- Opposite quaternion signs represent the same 3D rotation.

## Example and benchmark

- [2D and 3D transforms](../../../../examples/std/math/linear/transforms.fpas)
- [Batch benchmark](../../../../benchmarks/std/math/linear.fpas)

## Source

- [Public facade](../../../../src/fpas/std/math/linear.fpas)
- [Vectors](../../../../src/fpas/std/math/linear/vectors.fpas)
- [Matrices](../../../../src/fpas/std/math/linear/matrices.fpas)
- [Quaternions](../../../../src/fpas/std/math/linear/quaternions.fpas)
- [Tests](../../../../tests/fpas/std/math/linear.fpas)
- [Example](../../../../examples/std/math/linear/transforms.fpas)
- [Benchmark](../../../../benchmarks/std/math/linear.fpas)
