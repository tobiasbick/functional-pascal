# Strings

`string` stores immutable UTF-8 text. Write [string literals and character codes](../basics/comments.md#string-literals-and-character-codes) to specify text in source.

| Expression | Result |
| --- | --- |
| `Text.Length()` | Number of Unicode scalars as `int64` |
| `Text[I]` | `char` at zero-based `int64` scalar index `I` |
| `Left + Right` | Concatenated text |
| `Part in Text` | Whether `Text` contains the substring `Part` |
| `Text.ToUtf8Bytes()` | UTF-8 bytes as `array of uint8`, including embedded zero bytes |
| `string.FromCodePoint(Code := 65)` | One-scalar string `'A'` |

The native runtime caches the scalar count after the first `Length()` call.
Sequential indexing reuses the last position in either direction. Distant jumps can still scan intervening bytes.
See the [string header](../../program-structure/compiler/native-layout.md#object-kinds).

An out-of-range index fails at runtime. `string.FromCodePoint` accepts a Unicode scalar as `int64`.
Use its name without parentheses where a `function(Code: int64): string` is expected.

Use `cast Text[I] as string` when an operation needs text. Use
[`Std.Text.Unicode`](../../std/text/unicode.md) for grapheme clusters, which can span several scalars.

Use [Std.Text.Strings](../../std/text/strings.md) to search, split, join, trim,
and transform strings.

See the [UTF-8 tests](../../../../tests/fpas/compiler/conformance/analysis/encoding.fpas) and the [standard UTF-8 routines](../../std/text/utf8.md).

[Types](README.md)

## Count scalars and bytes

The fourth scalar needs two bytes in UTF-8. Index 3 selects the complete scalar.

```pascal run
program TextSize;

uses Std.Console as Console;
uses Std.Text.Format as Format;

begin
  const Word: string := 'café';
  Console.WriteLn(Format.Int64(Word.Length(), Format.Radix.Decimal));
  Console.WriteLn(Format.Int64(Word.ToUtf8Bytes().Length(), Format.Radix.Decimal));
  Console.WriteLn(cast Word[3] as string);
end;

end program;

```

```text stdout
4
5
é
```
