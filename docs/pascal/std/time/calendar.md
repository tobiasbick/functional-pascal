# `Std.Time.Calendar`

Import `Std.Time.Calendar` for Gregorian calendar dates, civil clock times,
and arithmetic in calendar units. Dates use the Gregorian rules throughout
`0001-01-01` to `9999-12-31`.

## Date and time values

| Type | Meaning |
| --- | --- |
| `Date` | A year, month, and day on the civil calendar. |
| `TimeOfDay` | The clock reading within one day, with a nanosecond fraction. |
| `LocalDateTime` | A `Day: Date` and a `Clock: TimeOfDay` without zone rules. |
| `WeekDate` | The ISO week year, week number, and weekday. |

Use `MakeDate(Year, Month, Day)` and `MakeTime(Hour, Minute, Second, Nanosecond)`
to validate components. Both return a result with `CalendarError` on failure.
`Parts(Date)` returns `DateParts`. `Clock(TimeOfDay)` returns `ClockParts`. The
latest time of day is `23:59:59.999999999`. A civil time can be ambiguous
or skipped when a [zone](zones.md) changes its offset.

`FromUtc` converts a [Time.Instant](../time.md) to calendar components in UTC.
`ToUtc` interprets a `LocalDateTime` as UTC and returns its instant.
For local time in a named zone, use `Zones.At` and `Zones.Resolve`.

## Calendar arithmetic

| Routine | Behavior |
| --- | --- |
| `IsLeapYear(Year)`, `DaysInMonth(Year, Month)` | Apply the Gregorian leap-year and month-length rules. |
| `DayNumber(Date)`, `FromDayNumber(Number)` | Convert to or from signed calendar days since `1970-01-01`. |
| `AddDays(Date, Count)`, `DaysBetween(Start, Finish)` | Move a date or count a signed difference in calendar days. |
| `AddMonths(Date, Count)`, `AddYears(Date, Count)` | Shift a date and clamp its day to the last day of the destination month. |
| `DayOfWeek(Date)`, `DayOfYear(Date)` | Read the weekday or ordinal day of the year. |
| `IsoWeek(Date)`, `FromIsoWeek(Year, Week, Day)` | Convert between ISO week dates and Gregorian dates. |

ISO weeks start on Monday. Week 1 contains January 4. A date near New Year
can belong to the previous or next ISO week year. Arithmetic and ordinal
conversion report `OutOfRange` if the resulting date exceeds the supported years.
Use [Time.Duration](../time.md) for an elapsed interval measured in time units.

## ISO text

Use `ParseDate` and `FormatDate` for `YYYY-MM-DD`. Use `ParseTime` and
`FormatTime` for `hh:mm:ss` with an optional fraction of one to nine digits.
`ParseLocal` and `FormatLocal` join the date and time with `T`.
Formatting omits unnecessary trailing fractional zeros. Parsing reports
`InvalidFormat` for unsupported text and `InvalidDate` or `InvalidTime` for
an invalid component. For an explicit offset, use [RFC 3339](zones.md#rfc-3339).

```pascal run
program CalendarMonth;

uses Std.Console as Console;
uses Std.Time.Calendar as Calendar;

begin
  const January: Calendar.Date := Calendar.ParseDate('2024-01-31').Unwrap();
  const February: Calendar.Date := Calendar.AddMonths(January, 1).Unwrap();
  Console.WriteLn(Calendar.FormatDate(February));
end;

end program;

```

```text stdout
2024-02-29
```

## Tests

Run `bin/fpas test --filter Calendar tests/fpas/std/time-tests.fpasproj`.
[Calendar tests](../../../../tests/fpas/std/time/calendar.fpas)

## Source

[Gregorian calendar](../../../../src/fpas/std/time/calendar.fpas) ·
[ISO decimal text helpers](../../../../src/fpas/std/time/iso.fpas)
