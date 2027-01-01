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

Each field contains an expression. Expressions run once each, from left to right. Strings, characters,
booleans, numeric values and [complex numbers](../../std/math/complex.md) work directly. Convert other values to text first.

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

The compiler translates `$'Price: {Price:F2} EUR'` into the equivalent of
`Format.Text('Price: {0:F2} EUR', [Price])`. It resolves
[Std.Text.Format](../../std/text/format.md#composite-formatting) automatically.
The same format codes and limits apply. Missing expressions and unmatched
braces are compile errors. Invalid format codes and incompatible numeric
formats cause a runtime panic. Use `Format.TryText` for user-supplied patterns.

## Examples and source

- [Messages and colors](../../../../examples/std/text/format/interpolation.fpas)
- [Aligned receipt](../../../../examples/std/text/format/receipt.fpas)
- [Parser](../../../../src/fpas/compiler/compiler/syntax/interpolation.fpas)
- [Compiler tests](../../../../tests/bootstrap/interpolation.fpas) and
  [shared fixture](../../../../tests/fpas/compiler/interpolation.fpas)
