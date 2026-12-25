# Phase 2. Physical vectors

Start with [physical quantities](units.md) and the scalar interface in [Std.Math.Linear](../../pascal/std/math/linear.md).
`Std.Math.Linear` owns vectors, matrices, quaternions and their algorithms.
This phase owns the meaning of the components and the units of the results.

## 2.1 Agree on representation

1. Select one 2D and one 3D motion example. Specify axis directions, reference frame, origin and time step.
2. Compare records of typed components with a quantity-specific record around a mathematical vector.
3. Use canonical component values internally. Keep conversion factors and display choices outside loops.
4. Compare the vector precision with the [phase 1](units.md) scalar precision over long translations and repeated rotations.
5. If narrowing exceeds the error budget, retain the higher precision for scientific calculations. Review shared precision support with the vector plan.

Keep the dependency one way. The unit that defines physical vectors can import linear algebra and quantities.
The low-level math unit must remain usable without the science units.
Evaluate `Std.Units.Vectors` as the public home after both examples use the same operations.

## 2.2 Define typed operations

| Inputs | Operation | Result |
| --- | --- | --- |
| Two positions in the same frame | Subtract | Displacement |
| Position and displacement | Add | Position |
| Displacement and duration | Divide by a nonzero duration | Velocity |
| Velocity | Magnitude | Speed |
| Change in velocity and duration | Divide by a nonzero duration | Acceleration vector |
| Mass and acceleration vector | Scale | Force vector |
| Force and displacement | Dot product | Work as energy |
| Lever arm and force | Cross product | Torque vector |

Use explicit frame conversions before combining coordinates from different frames.
Apply translation to positions. Apply rotation to positions and free vectors.
Return a dimensionless direction from normalization. Handle the zero vector explicitly.
Keep coordinate conversion to pixels and integer ticks at the [game boundary](../../pascal/std/game/physics2d.md#choose-the-units).

## 2.3 Verify the boundary

- Check a displacement of 3 m and 4 m over 2 s. The speed must be 2.5 m/s.
- Rotate a velocity by a quarter turn. Check its direction and magnitude independently.
- Translate the origin and verify that displacement and velocity remain unchanged.
- Test perpendicular force and displacement for zero work. Reverse a cross product and check the sign.
- Reject a position where a velocity is required. Check mixed units and conversions near the precision limit.

Repeat batch measurements with raw and typed components using the [benchmark suite](../../pascal/program-structure/cli/benchmarks.md).
Report packing time, allocations and numerical error separately. Check loop behavior against [native SIMD and loop vectorization](../../pascal/program-structure/compiler/native-vector-loops.md).
Pass the scalar fixtures to [physics](physics.md). Keep later SIMD and GPU choices independent of public quantity types.
