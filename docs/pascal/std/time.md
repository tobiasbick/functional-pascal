# `Std.Time`

Import `Std.Time` for absolute timestamps, elapsed durations, and host clocks.
Use [Calendar](time/calendar.md) for dates and clock times. Use [Zones](time/zones.md)
to associate a civil time with a location.

## Types

- `Instant` is a point on the Unix time scale with nanosecond precision.
- `Duration` is a signed interval measured in nanoseconds.
- `UnixParts` exposes signed `Seconds` since `1970-01-01T00:00:00Z` and a
  `Nanosecond` fraction in `0..999999999`.
- `IoError` is the [shared I/O error family](io/fs.md#errors-and-effects).

Instant and duration values have the range of signed 64-bit seconds plus a
fraction. The Unix time scale treats each day as 86400 seconds.
`FromUnix(-1, 500000000)` gives the instant half a second before the epoch.

## Routines

| Routine | Behavior |
| --- | --- |
| `Now()` | Read the current UTC instant at the system clock's precision. |
| `UnixSeconds()` | Read the wall clock in whole unsigned Unix seconds. |
| `FromUnix(Seconds, Nanosecond)` | Construct an instant or return `TimeError.InvalidNanosecond`. |
| `ToUnix(Value)` | Decompose an instant into seconds and a nonnegative fraction. |
| `FromSeconds`, `FromMilliseconds` | Create durations from signed whole units. |
| `FromNanoseconds(Total)`, `TotalNanoseconds(Value)` | Convert durations to or from exact `int128` nanoseconds. |
| `AddDuration(Left, Right)`, `SubtractDuration(Left, Right)` | Compute the sum or difference of two durations. |
| `Add(Moment, Delta)` | Shift an instant by a signed duration. |
| `Between(Start, Finish)` | Return the signed duration from the start to the finish. |
| `Compare(Left, Right)` | Return `-1`, `0`, or `1` in chronological order. |
| `MonotonicMilliseconds()`, `MonotonicNanoseconds()` | Read an unsigned monotonic timestamp from an unspecified origin. |

Arithmetic outside the supported range returns `TimeError.OutOfRange`.
Clock reads return `IoError.Other` when the operating system cannot provide the time.
Read the clocks outside [contracts](../language/functions/contracts.md).
Measure elapsed time by subtracting readings from the same monotonic routine.
Use the [timer API](execution/timers.md) to wait for a duration.

## Example

The example crosses the Unix epoch without losing a fractional second.

```pascal run
program UnixArithmetic;

uses Std.Console as Console;
uses Std.Time as Time;
uses Std.Time.Calendar as Calendar;

begin
  const Epoch: Time.Instant := Time.FromUnix(0, 0).Unwrap();
  const Earlier: Time.Instant := Time.Add(Epoch, Time.FromMilliseconds(-250)).Unwrap();
  Console.WriteLn(Calendar.FormatLocal(Calendar.FromUtc(Earlier).Unwrap()));
end;

end program;

```

```text stdout
1969-12-31T23:59:59.75
```

[Clock example](../../../examples/std/time/clock.fpas)

## Tests

Run `bin/fpas test tests/fpas/std/time-tests.fpasproj`.
The tests cover clock reads, normalization around the epoch, arithmetic, and overflow.

[Clock and arithmetic tests](../../../tests/fpas/std/time/clock.fpas) ·
[Native clock tests](../../../tests/native/process/streams.fpas)

## Source

[Public clock and duration API](../../../src/fpas/std/time.fpas) ·
[Shared integer time arithmetic](../../../src/fpas/std/time/arithmetic.fpas)
