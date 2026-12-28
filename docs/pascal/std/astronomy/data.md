# External astronomical data

Supply local files. The SDK makes no network requests and contains no planetary kernel or IERS series files.
Check the edition, validity interval and publisher's terms before use. The normal test suite uses small offline fixtures.

## Planetary states

Import `Std.Astronomy.Ephemeris` as `Eph`.
`Eph.State(Data, Target, Center, AtEpoch)` reads a geometric Cartesian state in meters and meters per second.
Supply the bytes of a little-endian [DAF/SPK file](https://naif.jpl.nasa.gov/pub/naif/toolkit_docs/C/req/spk.html), such as DE440s.
Use a direct type 2 segment in frame 1 (J2000) and a TDB epoch. The last matching segment takes priority.
The evaluator computes position and velocity from the same Chebyshev coefficients. Both time endpoints are valid.

For a heliocentric Earth–Moon barycenter, subtract segment 10 relative to 0 from segment 3 relative to 0.
Use the same epoch for both. The routine applies no light-time or aberration correction and constructs no segment chains.
An unsupported file, missing segment, unsupported matching segment, wrong time scale or invalid record returns `KernelError`.
Treat the buffer as the original data. Structural checks cannot verify a publisher's identity or detect all data changes.

## Earth orientation

Use `Std.Astronomy.Tables.ReadDaily(Text, Day)` with a [finals2000A](https://maia.usno.navy.mil/ser7/readme.finals2000A) file.
`Day` is the integral UTC modified Julian day at midnight.
The result contains the Bulletin A pole coordinates in arcseconds, UT1 minus UTC in seconds, and a prediction flag.
The reader selects an exact row. Blank future dates and missing days return `NoCoverage`.

`Std.Astronomy.Tables.LeapSecondsAt(Text, AtEpoch)` reads an NTP leap-second list.
It returns TAI minus UTC in seconds. Use a UTC epoch at or after the first transition and before the exclusive `#@` expiration.
Invalid or unordered transitions and missing expiration markers return `InvalidTable`.
These functions leave the embedded [time table](../astronomy.md#leap-second-table-and-validity-interval) unchanged.

## Frame bias, precession and nutation

Use `Std.Astronomy.Orientation.BiasPrecession(AtEpoch)` to transform a GCRS column vector to the mean equator of date.
Use `PrecessionNutation(AtEpoch, LongitudeTable, ObliquityTable)` for the true equator and equinox.
Both functions take TT within two Julian centuries of J2000 and return a [Matrix3](../math/linear.md).
Transpose the rotation for the inverse transformation.

The second routine reads IERS Conventions 2010 tables 5.3a and 5.3b.
It evaluates the IAU 2000A series with IAU 2006 corrections at the published 0.1 microarcsecond cutoff.
Supply all 1,358 longitude terms and 1,056 obliquity terms in order, including their time-dependent parts.
Reuse the resulting matrix for all positions with the same epoch.
The matrix excludes Earth rotation and polar motion.

## Reproduce the comparison

Place the following files in one directory under the names shown.
The SHA-256 values refer to files retrieved on 2026-12-28. Bulletin and time-zone data change with new publications.
The links identify the data sources. Obtain the files directly from the publishers or the listed mirror.

| Local file and data provider | SHA-256 |
| --- | --- |
| [de440s.bsp, NASA NAIF](https://naif.jpl.nasa.gov/pub/naif/generic_kernels/spk/planets/de440s.bsp) | `c1c7feeab882263fc493a9d5a5b2ddd71b54826cdf65d8d17a76126b260a49f2` |
| [finals.all, IERS via USNO](https://maia.usno.navy.mil/ser7/finals2000A.all) | `71d2f74e5e987a245b6bf3af9444b7fc21d158c7f44d20127d3ab4f8a7d8af5d` |
| [leap.list, IERS via IANA](https://data.iana.org/time-zones/data/leap-seconds.list) | `db5a895f16853b03bfc865e8d68f9fc8710ef1740e3400c701cd46a5bbbc3433` |
| [tab5.3a.txt, IERS via Orekit](https://gitlab.orekit.org/orekit/orekit/-/raw/develop/src/main/resources/assets/org/orekit/IERS-conventions/2010/tab5.3a.txt) | `6da73bfe10873ac815520d00fffd67114d647a34afebc5946cfc275e73693f32` |
| [tab5.3b.txt, IERS via Orekit](https://gitlab.orekit.org/orekit/orekit/-/raw/develop/src/main/resources/assets/org/orekit/IERS-conventions/2010/tab5.3b.txt) | `f0dff02c78809b629cc64e2a9fbeffaea5ae20f67e1a62a0ed966f8624807557` |

Run the [data check](../../../../examples/std/astronomy/check_data.fpas) with the directory path.

```sh
fpas run check_data.fpas -- data
```

The example checks the [ERFA pnm06a reference](https://github.com/liberfa/erfa/blob/master/src/t_erfa_c.c) at MJD 50123.9999 TT.
The largest observed matrix entry error was 5.01 × 10⁻¹⁴ or less. The acceptance limit is 10⁻¹¹.
It also checks the TAI and UT1 offsets at UTC dates near J2000.

The [JPL Horizons API](https://ssd-api.jpl.nasa.gov/doc/horizons.html) supplied geometric DE441 states on 2026-12-28.
Use target 3, center `500@10`, ICRF, `VEC_TABLE=2`, `VEC_CORR=NONE`, `KM-S`, and TDB Julian dates 2451545, 2451546 and 2451635.
The example uses [equatorial coordinates](https://ssd.jpl.nasa.gov/api/horizons.api?format=text&COMMAND=3&OBJ_DATA=NO&MAKE_EPHEM=YES&EPHEM_TYPE=VECTORS&CENTER=500%4010&REF_PLANE=FRAME&REF_SYSTEM=ICRF&TIME_TYPE=TDB&VEC_CORR=NONE&VEC_TABLE=2&OUT_UNITS=KM-S&CSV_FORMAT=YES&TLIST=2451545.0%2C2451546.0%2C2451635.0) and converts kilometers to meters.
The largest component differences were 4.58 × 10⁻⁵ m and 6.92 × 10⁻¹¹ m/s, within 1 m and 10⁻⁶ m/s.
The [orbit tests](../../../../tests/fpas/std/astronomy/orbit.fpas) use the [ecliptic query](https://ssd.jpl.nasa.gov/api/horizons.api?format=text&COMMAND=3&OBJ_DATA=NO&MAKE_EPHEM=YES&EPHEM_TYPE=VECTORS&CENTER=500%4010&REF_PLANE=ECLIPTIC&REF_SYSTEM=ICRF&TIME_TYPE=TDB&VEC_CORR=NONE&VEC_TABLE=2&OUT_UNITS=KM-S&CSV_FORMAT=YES&TLIST=2451545.0%2C2451546.0%2C2451635.0) for the same dates.
The SHA-256 digests of the original text responses include the request time, which changes on a new retrieval.

| Frame | SHA-256 |
| --- | --- |
| Equatorial | `729053d85b44288492079b1ec1139df379328e854baf501c2ed3ceda7a14d5ab` |
| Ecliptic | `789c9f468b3dc924e1615f6f5cde0428366aeb3caeff239a1aaab59bace29232` |

## Source

- [Ephemeris reader](../../../../src/fpas/std/astronomy/ephemeris.fpas)
- [Earth orientation and leap seconds](../../../../src/fpas/std/astronomy/tables.fpas)
- [Rotation series](../../../../src/fpas/std/astronomy/orientation.fpas)
- [Data tests](../../../../tests/fpas/std/astronomy/data.fpas)
