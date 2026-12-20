# Dictionaries

`dict of K to V` associates each key with one value. Keys must satisfy [`Equatable`](generics.md#type-constraints).
For example, `['a': 1, 'b': 2]` maps strings to integers. The empty literal `[:]` requires an expected dictionary type.
Use a leading colon only in `[:]`. For a nonempty dictionary, start with the first key.

| Operation | Behavior |
| --- | --- |
| `Table.Length()` | Returns the number of entries as `int64`. |
| `Key in Table` | Tests whether an equal key exists. |
| `Table[Key]` | Returns the value. A missing key fails at runtime. |
| `Table[Key] := Value;` | Inserts or updates an entry in a writable dictionary. |
| `for Key: K in Table do` | Visits the keys in insertion order. |

Positive and negative floating-point zero identify the same key. This also applies to floating-point fields of compound keys.
When you update an entry with an equal key, the dictionary keeps the original key and its position.
The [native numeric test](../../../../tests/native/numerics/float64.fpas) checks lookup, replacement, and removal with compound keys.

Use [`Std.Collections.Dictionaries`](../../std/collections/dictionaries.md) for `TryGet`, `Remove`, `Keys`, and `Values`.

[Types](README.md)

## Count repeated words

Insert each new word once. Later updates preserve its position.

```pascal run
program Frequency;

uses Std.Console as Console;
uses Std.Text.Format as Format;

begin
  const Words: array of string := ['tea', 'milk', 'tea'];
  var Counts: dict of string to int64 := [:];
  for Word: string in Words do
    if Word in Counts then
      Counts[Word] := Counts[Word] + 1;
    else
      Counts[Word] := 1;
    end if;
  end for;

  for Key: string in Counts do
    Console.WriteLn(Key + ' ' + Format.Int64(Counts[Key], Format.Radix.Decimal));
  end for;
end;

end program;

```

```text stdout
tea 2
milk 1
```
