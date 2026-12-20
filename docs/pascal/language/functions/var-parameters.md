# `var` parameters (exclusive borrows)

A `var` parameter grants a routine temporary exclusive write access to a
caller's storage location:

```pascal fragment=declarations
procedure Swap(var Left: int64; var Right: int64);
begin
  const Temp: int64 := Left;
  Left := Right;
  Right := Temp;
end procedure;
```

## Call-site syntax

Pass a `var` argument with an explicit `var` marker before a writable designator:

```pascal fragment=swap
  Swap(var A, var B);
  Swap(Right := var B, Left := var A);
```

Writable designators are:
- local or global `var` bindings
- `var` parameters forwarded to another call
- record fields (`.Field`) and array/dictionary elements (`[Index]`) rooted at
  a writable binding

Constants, value parameters, string elements, computed expressions, and resource
bindings cannot be passed as `var` arguments.
The key of a borrowed dictionary element must already exist.

## Exclusivity and overlap checks

- The caller evaluates each `var` designator once in argument order.
  The exclusive borrow lasts until the call returns or fails.
- Two locations overlap when they refer to the same location or one contains the
  other (for example `var Rec` and `var Rec.Field`, or `var Items[I]` and
  `var Items[J]` when `I = J`). Distinct fields or distinct indices may be
  borrowed simultaneously.
- Statically provable overlaps (such as `Swap(var X, var X)`) fail at compile
  time.
- A later argument of the same call cannot read the borrowed binding. For
  example, `Update(var X, X + 1)` fails at compile time. Copy the value to a
  local constant before the call.
- Dynamic indexed overlaps (such as `Swap(var Items[I], var Items[J])` when
  `I = J`) fail at runtime (`FP5102`) before entering the callee.
- Writes through a `var` parameter are immediately visible to the caller, even
  if the callee later exits early or fails.

The [borrow example](../../../../tests/fpas/compiler/borrows.fpas) passes writable elements and fields. See [functions and procedures](README.md) for call syntax.

## Update caller storage

The caller can read the new value after the exclusive borrow ends.

```pascal run
program Counter;

uses Std.Console as Console;
uses Std.Text.Format as Format;

procedure Increment(var Value: int64);
begin
  Value := Value + 1;
end procedure;

begin
  var Count: int64 := 4;
  Increment(var Count);
  Console.WriteLn(Format.Int64(Count, Format.Radix.Decimal));
end;

end program;

```

```text stdout
5
```
