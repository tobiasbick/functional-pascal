# `Std.Time.Zones`

Import `Std.Time.Zones` to convert between [instants](../time.md) and
[civil times](calendar.md) with a UTC offset or a named time zone.
A `UtcOffset` is a signed number of seconds east of UTC. A `TimeZone`
provides the rules that select the offset at each instant.

## Load a zone

| Routine | Source of rules |
| --- | --- |
| `Utc()` | A built-in zero-offset zone. |
| `MakeOffset(Seconds)`, `Fixed(Name, Offset)` | A fixed offset less than 24 hours in magnitude. |
| `Open(Name)` | An IANA name in the configured TZif database, such as `Europe/Berlin`. |
| `OpenFrom(Directory, Name)` | An IANA name under an explicit TZif directory. |
| `FromTzif(Name, Bytes)` | Caller-supplied Unix-scale TZif data. |
| `System()` | The process configuration or the operating system's local zone. |

`Open` uses `TZDIR` when set. On Linux, it otherwise searches `/usr/share/zoneinfo`.
On Windows, set `TZDIR`, pass a directory to `OpenFrom`, or supply TZif bytes.
Named IANA data comes from the operating system or the application deployment.
Keep the rule data up to date if the application needs recent changes in civil time.
Load a zone once and reuse it for conversions.

`System` honors `TZ`. Set it to an IANA name, an absolute TZif path, or a POSIX
TZ string with explicit rules when daylight saving applies. Empty `TZ` selects UTC.
If `TZ` is unset, Linux reads `/etc/localtime`. Windows uses the local Windows
zone and its annual rules from 1601 onward. Windows system conversions expose
an empty abbreviation. A Windows system zone uses the active system settings
at conversion time.

The TZif reader accepts versions 1 to 4, files up to one MiB, and offsets
with second precision. The reader uses stored transitions for historical dates
and a TZif footer for future dates. Use Unix-scale zone data. Leap-second-adjusted
TZif files return `InvalidData`.
The reader checks the [TZif transition indicators](https://www.rfc-editor.org/rfc/rfc9636.html#section-3.2).
Each indicator must be 0 or 1. A UT indicator of 1 requires a standard-time indicator of 1.
Transition times can cross a year boundary.
When the next daylight period starts as the previous one ends,
[daylight time applies all year](https://www.rfc-editor.org/rfc/rfc9636.html#section-3.3.1).

## Convert an instant or civil time

`At(Zone, Moment)` returns a `ZonedDateTime` with `Moment`, `Civil`, `ZoneId`,
`Offset`, `Abbreviation`, and `Daylight`. `OffsetSeconds(Value)` reads the offset
as seconds east of UTC.

`Resolve(Zone, Civil)` returns a unique mapping or an expected error.
The local date must fall in years 1 through 9999.
The UTC instant can fall outside those years.
An invalid local day or time returns `OutOfRange`.
A forward change can skip a local time. That returns `NonexistentLocalTime`.
A backward change can repeat a local time. That returns
`AmbiguousLocalTime(Earlier, Later)` with the earliest and latest matching instants.
For example, `2026-10-25T02:30:00` in Berlin can mean `00:30Z` or `01:30Z`.
Choose an instant explicitly before continuing. Use calendar arithmetic for
civil date changes and elapsed durations for absolute-time changes.

## RFC 3339

`ParseRfc3339(Text)` returns an `OffsetDateTime` with an absolute `Moment` and
an optional `Offset`. It accepts `Z` or `±hh:mm` and up to nine fractional digits.
The RFC 3339 spelling `-00:00` gives `None` because the local offset is unknown.
`FormatRfc3339(Value)` preserves that marker and formats known zero offsets as `Z`.
It returns `OffsetHasSeconds` for a historical offset with a nonzero seconds part.
The library uses the Unix time scale. Leap seconds are outside this text profile.

```pascal run
program OffsetExample;

uses Std.Console as Console;
uses Std.Time.Calendar as Calendar;
uses Std.Time.Zones as Zones;

begin
  const Stamp: Zones.OffsetDateTime := Zones.ParseRfc3339('2026-12-08T11:30:00+05:30').Unwrap();
  const Utc: Zones.ZonedDateTime := Zones.At(Zones.Utc(), Stamp.Moment).Unwrap();
  Console.WriteLn(Calendar.FormatLocal(Utc.Civil));
end program;

```

```text stdout
2026-12-08T06:00:00
```

## Tests

Run `bin/fpas test --filter Zones tests/fpas/std/time-tests.fpasproj`.
The tests use TZif fixtures for historic and future transitions and local-time errors.
They check [localized clock readings](../globalization.md) across the spring gap and autumn overlap in Berlin.
They also check that two zone types can share an abbreviation and have different offsets.
[Time-zone tests](../../../../tests/fpas/std/time/zones.fpas)

## Source

- [Zone and timestamp API](../../../../src/fpas/std/time/zones.fpas)
- [TZif decoder](../../../../src/fpas/std/time/zones/tzif.fpas)
- [POSIX transition rule parser](../../../../src/fpas/std/time/zones/posix.fpas)
- [Time zone rule model and lookup](../../../../src/fpas/std/time/zones/rules.fpas)
- [Windows system zone adapter](../../../../src/fpas/std/time/zones/windows.fpas)
