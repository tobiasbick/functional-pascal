# Functional programming in FPAS

Suppose a station reports temperatures in degrees Celsius. Each report contains a value or a reason for its absence.
Calculate the sum of the positive readings. Distinguish a sum of zero from a batch with no measurements.

## Model the input

Use a [record](../language/types/records.md) for fields that belong together.
Use an [enum](../language/types/enums.md) for alternatives.
A missing reading has no temperature. This prevents a missing sensor from contributing a fabricated zero.

## Pass behavior to the collection

[Std.Collections.Arrays](../std/collections/arrays.md) accepts functions as arguments.
Pass the name `Positive` to supply a function. Write `Positive(3)` to call it immediately.

1. `Filter` keeps reports that contain a measurement.
2. `Map` extracts one integer from each retained report.
3. A second `Filter` keeps positive temperatures.
4. `Fold` starts with zero and calls `Add` with the running total and the next value.

```pascal run
program Weather;

uses Std.Collections.Arrays as Arrays;
uses Std.Console as Console;
uses Std.Text.Format as Format;

type Reading = enum
  Offline;
  Measured(Degrees: int64);
end enum;

type Report = record
  public Site: string;
  public Value: Reading;
end record;

function Available(Item: Report): boolean;
begin
  return Item.Value is Reading.Measured(_);
end function;

function Degrees(Item: Report): int64;
requires Available(Item);
begin
  case Item.Value of
    when Reading.Measured(const Value: int64):
      return Value;
    when Reading.Offline:
      panic('Missing reading');
  end case;
end function;

function Positive(Value: int64): boolean;
begin
  return Value > 0;
end function;

function Add(Total: int64; Value: int64): int64;
begin
  return Total + Value;
end function;

function SumPositive(Items: array of Report): option of int64;
begin
  const Valid: array of Report := Arrays.Filter(Items, Available);
  if Valid.Length() = 0 then
    return None;
  end if;

  const Values: array of int64 := Arrays.Map(Valid, Degrees);
  return Some(Arrays.Fold(Arrays.Filter(Values, Positive), 0, Add));
end function;

procedure PrintTotal(Items: array of Report);
begin
  case SumPositive(Items) of
    when Some(const Total: int64):
      Console.WriteLn(Format.Int64(Total, Format.Radix.Decimal));
    when None:
      Console.WriteLn('no measurements');
  end case;
end procedure;

begin
  const Batch: array of Report := [
    Report(Site := 'A', Value := Reading.Measured(3)),
    Report(Site := 'B', Value := Reading.Offline),
    Report(Site := 'C', Value := Reading.Measured(-2)),
    Report(Site := 'D', Value := Reading.Measured(4))
  ];

  PrintTotal(Batch);
  PrintTotal([Report(Site := 'A', Value := Reading.Measured(-2))]);
  PrintTotal([]);
end;

end program;

```

```text stdout
7
0
no measurements
```

## Keep output separate

The first batch yields `[3, -2, 4]`, then `[3, 4]`, then 7.
The second batch has a measurement. Its empty positive subset leaves the initial sum at zero.
The empty batch returns `None` before the fold.

Only `PrintTotal` chooses the output text. A test can call `SumPositive` directly without capturing console output.
Use [an expected error](../language/error-handling/option-result.md#report-a-missing-value) if callers must distinguish an empty batch from an offline station.
Keep the sum within the [integer range](../language/basics/primitive-types.md).

## Choose a transformation

Use `FilterMap` when one operation can return `Some` for a measurement and `None` for an offline station.
This removes the separate availability check and the precondition on `Degrees`.
For a large stream, a [loop with a local accumulator](../language/control-flow/loops.md#sum-positive-readings) can avoid intermediate arrays.

To make the threshold configurable, pass a [closure](../language/functions/closures.md#return-a-nested-function) that captures a limit.
To preserve the original report when correcting a site name, use a [record update](../language/types/records.md#move-a-point).

[Language semantics](../language/semantics.md) · [Examples](../examples/README.md) · [Handbook](../README.md)
