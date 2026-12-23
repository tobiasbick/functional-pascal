# Phase 7. Geography and astronomy

Review each proposed domain separately. Require a portable example, a defined accuracy target and independent reference cases.
Reuse [physical vectors](linear.md), [numerical methods](numerics.md) and [physics](physics.md).

## 7.1 Geography

1. Propose `Std.Geography` for geographic coordinates, bearings and surface distances.
2. Define latitude, longitude, height reference and coordinate reference system. Use named fields to distinguish coordinate order.
3. Validate latitude and document longitude normalization. Specify behavior at the poles and across the antimeridian.
4. Start with a spherical model and explicit radius. Verify zero distance and a quarter circumference on the equator.
5. Add an ellipsoid model with named parameters. Record the datum for GPS inputs and reject unsupported frame conversions.
6. Solve the direct problem from start, bearing and distance. Solve the inverse problem from two positions.
7. Compare with [published geodesic test cases](https://geographiclib.sourceforge.io/2009-03/geodesic.html). Include near-antipodal points and undefined bearings.

Report distance and angular errors separately. Document where the spherical approximation exceeds the intended tolerance.
Keep device access, location permissions, map tiles and network services outside the calculation unit.

## 7.2 Astronomy

Propose `Std.Astronomy` for coordinate conversions and bounded orbital calculations.
Use [Std.Time](../../pascal/std/time.md) as the host time interface. Label the astronomical time scale and epoch explicitly.

1. Select the first coordinate frames, origin, axis orientation and angle convention. Define the valid epoch range.
2. Specify conversions between supported time scales. Identify any required leap-second or Earth rotation tables and their validity intervals.
3. Reject dates outside the supported data range. Keep a Unix timestamp distinct from a dynamical time argument.
4. Start with Cartesian and spherical coordinates. Test axes, longitude wraparound and the undefined direction at the origin.
5. Add a two-body orbit using the gravitational parameter and an explicit initial state. Verify a circular orbit after one period.
6. Compare coordinate conversions with [IAU SOFA](https://www.iausofa.org/) reference cases.
7. Compare selected positions with [JPL Horizons](https://ssd.jpl.nasa.gov/horizons/) using the same epoch, observer, center, frame and correction settings.

Record model differences separately from numerical error. A two-body model omits perturbations that a reference ephemeris can include.
Keep comparisons reproducible with dated local fixtures under the [data rules](verification.md#maintain-reference-data).

## 7.3 Decide which units to publish

- Publish each domain only for its verified models, precision and input range.
- Keep optional large data tables separate from small calculation routines.
- Document unavailable or expired data and ambiguous coordinates as explicit outcomes.
- Collect mistakes involving angles, frames, epochs or dimensions for the [compiler study](dimensions.md).
- Require a separate use case and data review before adding another scientific domain.
