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
