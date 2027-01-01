# String interpolation

Write `$'Hello, {Name}!'` to insert a value into a string. The dollar sign
must touch the opening apostrophe. Keep the whole expression on one line.
Ordinary [single-quoted strings](comments.md#string-literals-and-character-codes)
leave braces unchanged.

```pascal run
program Greeting;

uses Std.Console as Console;

begin
  const Name: string := 'Ada';
  const Price: float64 := 12.5;
  Console.WriteLn($'Hello, {Name}! Two cost {Price * 2.0:F2} EUR.');
end;

end program;

```

```text stdout
Hello, Ada! Two cost 25.00 EUR.
```

Each field contains an expression. Expressions run once each, from left to right.
Without a format code, a field accepts any [`Printable` value](../types/generics.md#type-constraints).
It produces the same text as [`Console.WriteLn`](../../std/console.md#rules) without the final line break.
Alignment adds spaces around that text.

```pascal run
program OrderSummary;

uses Std.Console as Console;

type Item = record
  Name: string;
  Counts: array of int64;
end record;

begin
  const Order: Item := Item(Name := 'Tea', Counts := [2, 3]);
  Console.WriteLn($'Order: {Order}');
end;

end program;

```

```text stdout
Order: (Name: "Tea", Counts: [2, 3])
```

In generic code, use `where T: Printable` to insert a value of type `T`.
The compiler rejects functions and owned resources, including those in fields or payloads.

## Formatting a field

| Field | Meaning |
| --- | --- |
| `{Count:D3}` | Pad the integer with zeros to at least three digits |
| `{Color:X6}` | Use at least six uppercase hexadecimal digits |
| `{Price:F2}` | Print exactly two decimal places |
| `{Name,-12}` | Align left in at least twelve Unicode scalars |
| `{Price,8:F2}` | Align the formatted number right in at least eight scalars |

Write `{{` and `}}` for literal braces. For example, `$'{{{7:D3}}}'` produces `{007}`.
Write `''` for an apostrophe in the text. Double quotes need no escape.
For example, `$'It''s "{Name}"'` produces `It's "Ada"` when `Name` is `'Ada'`.
Inside a field, use ordinary string literals as in `$'Result: {Choose('yes', 'no')}'`.
Keep nested interpolations in separate bindings.

Use a numeric code for an integer, real number or [complex number](../../std/math/complex.md#formatting-and-examples).
The compiler resolves [Std.Text.Format](../../std/text/format.md#composite-formatting) automatically.
The same format codes and limits apply. Missing expressions and unmatched braces are compile errors.
Invalid codes or incompatible arguments cause a runtime panic.
For a pattern from a user or file, call `Format.TryText` and handle the result.

## Examples and source

- [Messages and colors](../../../../examples/std/text/format/interpolation.fpas)
- [Aligned receipt](../../../../examples/std/text/format/receipt.fpas)
- [Parser](../../../../src/fpas/compiler/compiler/syntax/interpolation.fpas)
- [Compiler tests](../../../../tests/bootstrap/interpolation.fpas) and
  [shared fixture](../../../../tests/fpas/compiler/interpolation.fpas)
