# Calculate a receipt

Start after [Hello world](hello-world.md). Put the SDK directory on your `PATH`.
Work in an empty directory. Save each version as `main.fpas` and run `fpas run main.fpas`.
Use integer cents so that a price of 40 means exactly 40 cents.
Use small nonnegative values for the first two versions.

## Multiply quantity by price

```pascal run
program Receipt;

uses Std.Console as Console;
uses Std.Text.Format as Format;

function Total(Count: int64; Cents: int64): int64;
begin
  return Count * Cents;
end function;

begin
  const Quantity: int64 := 3;
  const Amount: int64 := Total(Quantity, 40);
  Console.WriteLn(Format.Int64(Amount, Format.Radix.Decimal));
end;

end program;

```

```text stdout
120
```

The function takes two typed parameters and returns one integer.
Separate parameter declarations with `;` and call arguments with `,`.
The two `const` bindings keep their initial values.
Only the last line converts the amount to text.

Change the quantity to 4. Check for an output of `160`.

## Add several lines

Group each quantity and price in a record. Store the records in an array.
Use `var` for the running total because each iteration replaces its value.

```pascal run
program Receipt;

uses Std.Console as Console;
uses Std.Text.Format as Format;

type Line = record
  public Count: int64;
  public Cents: int64;
end record;

function Total(Item: Line): int64;
begin
  return Item.Count * Item.Cents;
end function;

begin
  const Lines: array of Line := [Line(Count := 3, Cents := 40), Line(Count := 2, Cents := 15)];
  var Amount: int64 := 0;
  for Item: Line in Lines do
    Amount := Amount + Total(Item);
  end for;

  Console.WriteLn(Format.Int64(Amount, Format.Radix.Decimal));
end;

end program;

```

```text stdout
150
```

Try an empty array `[]`. The loop runs zero times and the amount stays zero.

## Reject invalid quantities

A negative quantity could reduce the receipt by mistake.
Return `None` for invalid input and `Some` for a valid amount, including zero.
Keep the upper bounds as [caller obligations](../language/functions/contracts.md) to prevent overflow.

```pascal run
program Receipt;

uses Std.Console as Console;
uses Std.Text.Format as Format;

function Total(Count: int64; Cents: int64): option of int64;
requires (Count <= 1000) and (Cents <= 1000000);
begin
  if (Count < 0) or (Cents < 0) then
    return None;
  end if;

  return Some(Count * Cents);
end function;

begin
  case Total(-1, 40) of
    when Some(const Amount: int64):
      Console.WriteLn(Format.Int64(Amount, Format.Radix.Decimal));
    when None:
      Console.WriteLn('invalid order');
  end case;
end;

end program;

```

```text stdout
invalid order
```

Change `-1` to `0` to see the difference between absence and zero.
If callers need the reason, [return an expected error and propagate it with `try`](../language/error-handling/option-result.md#report-a-missing-value).

Next, [move the calculation into a unit](first-project.md) so tests can call it directly.
