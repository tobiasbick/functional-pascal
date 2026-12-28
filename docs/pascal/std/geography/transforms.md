# Coordinate transformations

Import `Std.Geography.Transforms` as `T`. Construct the input with [Std.Geography](../geography.md).
Supply the transformation for the specific datums, coordinate epoch and area of use.
A reference ellipsoid alone cannot determine a datum shift.
The base function `Geo.ConvertSystem` still rejects a change of reference system without parameters.

## Static Helmert parameters

`T.ApplyHelmert(Point, Parameters)` converts an ellipsoidal coordinate to Earth-centered Cartesian meters.
The [position-vector convention](https://proj.org/en/stable/operations/transformations/helmert.html) uses a right-handed rotation vector.
Convert the supplied arcseconds to radians and multiply the scale in parts per million by 10⁻⁶.
For position `p`, rotation `r`, scale change `s` and translation `d`, the result is `d + (1+s) * (p + r × p)`.
This is a linearized rotation. Use it only for small rotations.
Reverse all three rotation signs for parameters published in the coordinate-frame convention.

The routine solves latitude on the target ellipsoid to 10⁻¹⁵ radians, with a limit of 16 iterations.
It excludes a central region where geodetic coordinates are ambiguous.
It rejects rotations over one degree and absolute scale changes of one million parts per million or more.
These input bounds do not guarantee accuracy for large rotations.

## Angular corrections

`T.ApplyGrid(Point, Grid)` applies a horizontal datum shift with bilinear interpolation.
Define the southwest node and positive node spacings in degrees.
Store northward and eastward corrections in arcseconds, in separate arrays.
Each row runs west to east. The southern row comes first.
Use at least two rows and two columns. Include every node and keep each array length equal to `Rows * Columns`.

A grid can cross the antimeridian. For example, three columns starting at 179° with 1° spacing cover 179°, 180° and −179°.
The four boundary edges are inclusive. The routine preserves the numeric ellipsoidal height.
It performs no vertical datum correction, interpolation over missing values or extrapolation.

Both routines require a WGS 84 or GRS 80 ellipsoidal height.
A source mismatch returns `FrameMismatch`. A sphere or unknown height reference returns `UnsupportedFrameConversion`.
Use the returned `GeographyError` to distinguish invalid input from an iteration limit.

## Source

- [Helmert transformation and grid interpolation](../../../../src/fpas/std/geography/transforms.fpas)
- [Cartesian checks, poles, grid boundaries and malformed input](../../../../tests/fpas/std/geography/transforms.fpas)
