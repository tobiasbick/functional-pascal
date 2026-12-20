# Std.Collections.Sequences

Import with `uses Std.Collections.Sequences as Sequences;`.
The operations take copies of [cursors](iterators.md) and start from
their current positions.

| Operation | Result |
| --- | --- |
| `Take(Source, Count)` | A cursor that reads at most `Count` items |
| `Skip(Source, Count)` | A cursor that skips `Count` items before it yields its first item |
| `Distinct(Source)` | A cursor that yields each `Equatable` value on its first occurrence |
| `Zip(Left, Right)` | A cursor that yields `Pair` records with fields `Left` and `Right` |
| `GroupBy(Source, KeyOf)` | A dictionary keyed by the `Equatable` value from `KeyOf(Item)` |

The cursor operations start reading when the result advances.
`Take(Source, 0)` reads no input. `Count` must be nonnegative.
`Zip` reads the left item first and stops when either input ends.
If the right input ends first, `Zip` can read one additional left item.
`GroupBy` consumes the rest of the input. It preserves first key order and
the input order of items in each group.

```pascal run
program ReadPrefix;

uses Std.Collections.Iterators as Iterators;
uses Std.Collections.Sequences as Sequences;
uses Std.Console as Console;

begin
  const Values: Iterators.Cursor of string := Iterators.FromArray(['a', 'b', 'c']);
  for Item: string in Sequences.Take(Sequences.Skip(Values, 1), 1) do
    Console.WriteLn(Item);
  end for;
end;

end program;

```

```text stdout
b
```

Source [Std.Collections.Sequences](../../../../src/fpas/std/collections/sequences.fpas).
