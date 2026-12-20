# Loops and blocks

## Counted `for`

```pascal fragment=total
  for I: int64 := 0 to 9 do
    Total := Total + I;
  end for;

  for J: int64 := 10 downto 1 do
    Total := Total + J;
  end for;
```

- Use `:= Low to High` for ascending loops and `:= High downto Low` for descending loops.
  Reserve `in` for iterables, including array slices.
- The loop variable requires an explicit integer (`int8`..`int128`,
  `uint8`..`uint128`) or subrange type and is immutable inside the loop body.
- Both bounds are evaluated once from left to right before the loop starts (and
  checked against subrange bounds when the counter is a subrange).
- A `to` loop runs zero times if the first bound exceeds the last. A `downto`
  loop runs zero times if the first bound is smaller. For example,
  `for I: int64 := 0 to -1` has an empty range.
- Iteration is inclusive of both bounds. At the final value, the loop exits
  without stepping past the limit (safe even at `int64` max or `uint8` max).

## `for in`

```pascal fragment=collections
  for Item: string in Names do
    Console.WriteLn(Item);
  end for;

  for Key: string in Scores do
    Total := Total + Scores[Key];
  end for;
```

- `for Item: T in Items[Low..High] do` visits an [inclusive array slice](../types/arrays.md#inclusive-slices).
  The source and both bounds are evaluated once, from left to right. The
  loop retains the original snapshot even if the body updates `Items`.
- Iterates elements of an `array of T` in index order, or keys of a
  `dict of K to V` in insertion order.
- `for Letter: char in Text do` iterates the Unicode scalars of a string in order.
- A record or type parameter that satisfies
  [`Iterable of T`](../types/constraints.md#iteration) yields items of type `T`.
  The loop calls `Iterate` once and advances the returned cursor. For the standard
  `ArrayView`, `ArrayList` and `ArrayDeque`, the native compiler can read the
  snapshot by index in the same order.
- [Standard collections and cursors](../../std/collections/iterators.md) yield
  items from a snapshot. Maps yield entries. A cursor loop advances a copy
  starting from the cursor's current position.
- The collection expression is evaluated once before iteration begins.
- The loop variable is immutable and scoped to the loop body.

## `while` and `repeat ... until`

```pascal fragment=loop-state
  while Remaining > 0 do
    Remaining := Remaining - 1;
  end while;

  repeat
    Step := Step + 1;
  until Step >= Limit;
```

- `while` tests its `boolean` condition before each iteration and closes with
  `end while;`.
- `repeat ... until` executes its body at least once and stops when the
  `boolean` condition becomes `true`.

## `break`, `continue`, `null`, and `begin ... end;`

- `break;` exits the innermost enclosing loop, releasing any `using const`
  resources owned inside the exited scopes.
- `continue;` releases resources in the current iteration's scopes and advances
  to the next iteration (or `until` check in `repeat`).
- `null;` is an explicit no-op statement (required when a branch or loop body
  performs no action).
- A plain `begin ... end;` statement creates a nested lexical scope and may be
  empty.

The [loop example](../../../../tests/fpas/compiler/loops.fpas) exercises counted loops and loop exits. See [control flow](README.md) for branching.

## Sum positive readings

Skip the negative reading. The next iteration adds 5 to the running total.

```pascal run
program Readings;

uses Std.Console as Console;
uses Std.Text.Format as Format;

begin
  const Values: array of int64 := [2, -1, 5];
  var Total: int64 := 0;
  for Value: int64 in Values do
    if Value <= 0 then
      continue;
    end if;

    Total := Total + Value;
  end for;

  Console.WriteLn(Format.Int64(Total, Format.Radix.Decimal));
end;

end program;

```

```text stdout
7
```
