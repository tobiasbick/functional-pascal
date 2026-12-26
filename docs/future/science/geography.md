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
