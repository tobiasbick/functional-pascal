# Std.Geography

Import `Std.Geography` as `Geo`.
The unit provides typed geographic coordinates, reference ellipsoids, spherical great-circle solvers, Karney (2013) ellipsoidal geodesic solvers, and Earth-Centered Earth-Fixed (ECEF) conversions over [`Std.Units`](units.md) and [`Std.Units.Vectors`](units/vectors.md).
`Std.Geography` stays independent of devices, location permissions, map tiles, and network services.

```pascal run
program GeographyPageDemo;

uses Std.Console as Console;
uses Std.Geography as Geo;
uses Std.Units as Units;
uses Std.Units.Vectors as Vec;

begin
  const East: Geo.GeographicCoordinate := Geo.GeographicCoordinate.Wgs84Degrees(
    0.0,
    179.0,
    0.0
  ).Unwrap();
  const West: Geo.GeographicCoordinate := Geo.GeographicCoordinate.Wgs84Degrees(
    0.0,
    -179.0,
    0.0
  ).Unwrap();
  const Crossing: Geo.DistanceResult := Geo.Inverse(East, West).Unwrap();
  const CrossingBearing: float64 := case Crossing.InitialBearing of
    when Geo.BearingResult.Defined(const Azimuth: Units.Angle): Azimuth.ToDegrees().Unwrap();
    when Geo.BearingResult.Undefined(_): -1.0;
  end case;

  const AntiA: Geo.GeographicCoordinate := Geo.GeographicCoordinate.Wgs84Degrees(
    0.0,
    0.0,
    0.0
  ).Unwrap();
  const AntiB: Geo.GeographicCoordinate := Geo.GeographicCoordinate.Wgs84Degrees(
    0.0,
    180.0,
    0.0
  ).Unwrap();
  const Anti: Geo.DistanceResult := Geo.Inverse(AntiA, AntiB).Unwrap();
  const AntiUndefined: boolean := Anti.InitialBearing is Geo.BearingResult.Undefined(_);
  const Ecef: Vec.Position3 := Geo.ToEcefPosition(AntiA).Unwrap();
  const Rejected: boolean := case Geo.ConvertSystem(AntiA, Geo.CoordinateReferenceSystem.Grs80) of
    when Error(Geo.GeographyError.UnsupportedFrameConversion(_, _)): true;
    when Error(_), Ok(_): false;
  end case;

  Console.WriteLn($'crossing={Crossing.Distance.ToMeters():F3} m init={CrossingBearing:F1} deg');
  Console.WriteLn($'antipodal={Anti.Distance.ToMeters():F3} m bearing_undefined={AntiUndefined}');
  Console.WriteLn($'ecef_x={Ecef.X().ToMeters():F1} m grs80_rejected={Rejected}');
end;

end program;

```

```text stdout
crossing=222638.982 m init=90.0 deg
antipodal=20003931.459 m bearing_undefined=true
ecef_x=6378137.0 m grs80_rejected=true
```

## Coordinates, systems, and vertical references

`GeographicCoordinate` is a named-field record with explicit units and reference metadata:

- `Latitude` (`Units.Angle`): latitude in `[-90°, 90°]`.
- `Longitude` (`Units.Angle`): longitude normalized into `(-180°, 180°]`.
- `Height` (`Units.Length`): vertical height relative to `HeightRef`.
- `HeightRef` (`HeightReference`): `Ellipsoidal`, `SphericalSurface`, or `Unspecified`.
- `System` (`CoordinateReferenceSystem`): `Wgs84`, `Grs80`, or `Sphere(RadiusMeters)`.

Use `GeographicCoordinate.Create`, `GeographicCoordinate.Wgs84Degrees`, or `GeographicCoordinate.SphereDegrees` to validate inputs.
The constructors reject non-finite values, latitudes outside `[-90°, 90°]`, and nonpositive sphere radii.
`Ellipsoid` exposes `Wgs84()`, `Grs80()`, `Sphere(Radius)`, and `Create(Name, SemiMajorAxis, InverseFlattening)`.
The unit exports `Wgs84SemiMajorAxisMeters` (`6378137.0`), `Wgs84InverseFlattening` (`298.257223563`), `Grs80InverseFlattening` (`298.257222101`), and `MeanEarthRadiusMeters` (`6371008.7714`).

## Angle normalization, poles, and antimeridian

- `NormalizeLongitudeDegrees(Degrees)` wraps finite longitudes into `(-180°, 180°]`. It maps `-180.0` to `180.0` and `-0.0` to `0.0`.
- `NormalizeAzimuthDegrees(Degrees)` wraps finite azimuths into `[0°, 360)`. It maps `360.0` and `-0.0` to `0.0`.
- Antimeridian crossings take the shortest longitude difference. From `179° E` to `179° W` on the equator, the initial bearing is `90°` east.
- `IsPole()` returns `true` when `|LatitudeDegrees()| >= 90° - 1e-12°`.
- Bearings at a geographic pole are undefined because all meridians meet there.

## Bearing results

`DistanceResult` and `DirectResult` store bearings in `BearingResult`:

- `BearingResult.Defined(Azimuth)` holds a normalized forward azimuth in `[0°, 360)`.
- `BearingResult.Undefined(Reason)` reports why no unique forward azimuth exists.

Keeping `BearingResult` separate from `Distance` ensures valid distances remain available when bearings are undefined.
Coincident points return `Distance = 0` with undefined bearings.
Exact antipodal points return the shortest surface distance (for example, `20,003,931.459 m` on WGS 84) with undefined bearings.

## Spherical and geodesic solvers

| Routine | Surface model | Purpose |
| --- | --- | --- |
| `SphericalInverse(Start, Finish, Radius)` | Exact sphere of `Radius` | Great-circle distance and bearings using `atan2` |
| `SphericalDirect(Start, InitialBearing, Distance, Radius)` | Exact sphere of `Radius` | Destination coordinate and final bearing |
| `GeodesicInverse(Start, Finish, Surface)` | Explicit `Ellipsoid` | Karney (2013) 6th-order inverse geodesic solver |
| `GeodesicDirect(Start, InitialBearing, Distance, Surface)` | Explicit `Ellipsoid` | Karney (2013) 6th-order direct geodesic solver |
| `Inverse(Start, Finish)` | Shared `Start.System` | Dispatches to spherical for `Sphere` or geodesic for `Wgs84`/`Grs80` |
| `Direct(Start, InitialBearing, Distance)` | Shared `Start.System` | Dispatches to spherical for `Sphere` or geodesic for `Wgs84`/`Grs80` |

`Inverse`, `SphericalInverse`, and `GeodesicInverse` require matching `CoordinateReferenceSystem` values and return `FrameMismatch` otherwise.
`Direct`, `SphericalDirect`, and `GeodesicDirect` preserve `Start.Height`, `Start.HeightRef`, and `Start.System` on the destination.

### Accuracy envelope

Choose `GeodesicInverse` and `GeodesicDirect` (or `Inverse` and `Direct` on `Wgs84`/`Grs80`) for survey and navigation accuracy.
The spherical model uses a constant radius and approximates Earth's oblate shape (`f ≈ 1/298.257`).
Over a `2°` equatorial arc (`179° E` to `179° W`), the mean sphere differs from WGS 84 by `248.822 m`.
Globally, spherical great-circle distances can differ from ellipsoidal geodesics by up to approximately `20 km` and exceed sub-kilometer tolerance.
Use `SphericalInverse` and `SphericalDirect` only when the caller explicitly models a sphere or tolerates spherical approximation error.

## ECEF and datum conversions

- `ToEcefPosition(Point)` converts a geodetic or spherical coordinate to a 3D `Std.Units.Vectors.Position3` in meters using the point's ellipsoid.
- `SameSystem(First, Second)` tests whether two `CoordinateReferenceSystem` values match exactly.
- `EllipsoidForSystem(System)` returns the `Ellipsoid` for `System`.
- `ConvertSystem(Point, Target)` returns `Point` unchanged when `SameSystem(Point.System, Target)` is `true`.
- For distinct systems (such as `Wgs84` to `Grs80`), `ConvertSystem` returns `UnsupportedFrameConversion` instead of silently retagging coordinates.

## Errors

All public `Std.Geography` routines return `result of (T, GeographyError)` for recoverable failures.

| `GeographyError` variant | Meaning |
| --- | --- |
| `InvalidLatitude(Degrees)` | Latitude was non-finite or outside `[-90°, 90°]` |
| `InvalidLongitude(Degrees)` | Longitude was non-finite |
| `InvalidRadius` | Sphere or reference radius was non-finite or nonpositive |
| `InvalidEllipsoid(Detail)` | Ellipsoid axis or flattening parameter was invalid |
| `NegativeDistance` | Direct distance input was negative |
| `FrameMismatch(First, Second)` | Inverse inputs used different coordinate reference systems |
| `UnsupportedFrameConversion(From, To)` | No datum transformation is defined between `From` and `To` |
| `ConvergenceFailed` | Iterative geodesic solver exceeded its iteration budget |
| `OutOfRange` | Input or computed numeric value was non-finite or out of range |

See the [geodesic route example](../../../examples/std/geography/geodesic_route.fpas) for antimeridian crossings, Flinders Peak to Buninyong, near-antipodal Karney Table 4 cases, and ECEF output.

Use [Std.Geography.Transforms](geography/transforms.md) to apply explicit Helmert parameters or an angular shift grid.

## Source

- [Geography model](../../../src/fpas/std/geography/model.fpas)
- [Spherical solver](../../../src/fpas/std/geography/spherical.fpas)
- [Ellipsoidal geodesic solver](../../../src/fpas/std/geography/geodesic.fpas)
- [Public facade](../../../src/fpas/std/geography.fpas)
- [Spherical unit tests](../../../tests/fpas/std/geography/spherical.fpas)
- [Geodesic unit tests](../../../tests/fpas/std/geography/geodesic.fpas)
- [Native geography tests](../../../tests/native/units/geography.fpas)
- [Geodesic route example](../../../examples/std/geography/geodesic_route.fpas)
- [Geography benchmark](../../../benchmarks/std/geography/geography.fpas)
