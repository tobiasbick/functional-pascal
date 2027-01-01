# Basics

Use these rules for values, control flow, arrays, dictionaries, and strings.
See the [agent reference](README.md) for other tasks.

## Types, literals and bindings

Primitive types are signed integers (`int8`, `int16`, `int32`, `int64`, `int128`),
unsigned integers (`uint8`, `uint16`, `uint32`, `uint64`, `uint128`), finite IEEE
754 binary floats (`float16`, `float32`, `float64`, `float128`), finite IEEE 754
decimal128 (`decimal`), `boolean`, Unicode scalar `char`, and UTF-8 `string`.

Decimal integers allow single `_` separators; hex literals start with `$`.
Fractional literals require digits on both sides of `.` (`1.5`, `2.0e-3`).
An expected type resolves compatible literals; otherwise whole numbers default
to `int64` and fractions to `float64`. Convert explicitly with `cast Value as Target`.
For a float, choose a rounding policy before converting to an integer, for example `cast Math.Floor(X) as int32`.
Use `Math.ExactInt64(X)` to reject a fractional `float64` at runtime. See [numeric conversions](../language/basics/primitive-types.md#conversions).
Use `const Letter: char := 'é';` for a single scalar. `cast Letter as int64`
returns its code point, and `cast Letter as string` returns one-scalar text.
`cast Code as char` requires a valid Unicode scalar code point of type `int64`.

Declare locals after `begin` with `const Name: Type := Expr;`,
`var Name: Type := Expr;`, or `using const Name: Type := Expr;`.
Keep local binding and parameter names distinct from visible values, routines,
types, and unit aliases. See [lexical scopes](../language/basics/variables.md#lexical-scopes-and-shadowing).

Nested `begin ... end;` introduces a block scope. Empty array
`[]`, empty dict `[:]`, `None`, `Ok(...)`, and `Error(...)` need an expected type.
Globals and unit declarations initialize in source order; unsafe forward calls
or captures fail with `FP3041`.

## Target directives

Use target directives to select source code at compile time.
Write each directive on its own line. Start with `#if target.os = 'windows'`.
Use `#elsif target.os = 'linux'` for Linux and WSL. Close the group with `#endif`.
Both targets use `target.arch = 'x86_64'`. Run `fpas env` to check the installed target.
See [source selection](../language/basics/target-directives.md#source-selection) for nesting and validation. <!-- repository-only -->

## Operators and control flow

Precedence from highest to lowest is postfix (`.`, `[]`, `()`, `with (...)`),
prefix (`-`, `try`, `cast ... as ...`), `* / div mod shl shr`, `+ -`,
comparisons (`= <> < > <= >= in is`),
`not`, then `and` / `or` / `xor`. Do not mix those three operators without
parentheses: `(A and B) or C`. Boolean `and` and `or` short-circuit. Integer
`and`, `or`, and `xor` evaluate both operands. `not` inverts a boolean and
complements an integer. For an integer, `Value[Index]` reads one bit as
`boolean` and `Value[Low..High]` reads an inclusive slice.

Binary arithmetic operands must have the same type after subrange widening.
`+` adds numbers and concatenates
strings or arrays. `/` divides floats/decimals; `div`/`mod` divide integers
(`div` truncates toward zero, `mod` keeps dividend sign). Overflow, division by
zero, and nonfinite float/decimal results fail at runtime (`FP5101`).

Branch and loop bodies must contain at least one statement; write `null;` for a
no-op. `if` statements take optional `elsif`/`else` (`end if;`); `if` expressions
require `else`. Counted `for I: T := Low to High do ... end for;` (or `downto`)
accepts any integer or subrange counter and exits at `High` without overflowing.
Both bounds are inclusive. An ascending loop skips the body if `Low > High`.
`for Item: T in Collection do` iterates array elements in index order,
dictionary keys in insertion order, or string scalars as `char`.
`while ... do ... end while;` tests before,
`repeat ... end repeat until ...;`
tests after. `break;` and `continue;` target the innermost loop.

## Arrays, dictionaries and strings

- Arrays (`array of T`, `[1, 2]`) and strings use zero-based `int64` indices.
  String indexing returns `char`. `+` concatenates arrays or strings.
- Use a [fixed array](../language/types/arrays.md#fixed-arrays) for inline storage of C-compatible elements.
  Supply a positive constant length and the exact number of values, for example `const Bytes: array of uint8 length 3 := [70, 70, 73];`.
- [Array slices](../language/types/arrays.md#inclusive-slices) include both indices. Store `Items[2..5]` for an independent copy or loop over it directly to avoid the copy.
- Dictionaries (`dict of K to V`, `['a': 1]`, empty `[:]`) require `Equatable`
  keys (no resources or callables) and preserve insertion order.
- Built-in dot operations: `.Length()` (on string, array, dict) and
  `Text.ToUtf8Bytes()` (returns `array of uint8`).
- Native factories: `array.CreateFilled(Count, Value)` (non-owning `T`),
  `array.Generate(Count, Item)` (calls `Item(0)..Item(Count-1)`, supports owned
  resources), and `string.FromCodePoint(Code)` (Unicode scalar to `string`). All three
  accept positional or named arguments and work as callable values.
- Use [`array.GenerateParallel(Count, Item)`](../language/concurrency/parallel.md#data-parallel-arrays) for independent indices. It preserves index order and requires a compute-only callback with a non-owning result.
- `Candidate in Container` checks array elements, dictionary keys, or substrings.
- [Std.Text.Strings](../std/text/strings.md) supplies split, join, trim, and scalar transforms.
- [Standard collections](../std/collections/README.md) include `ArrayList` for
  indexed edits, `ArrayDeque` for queue updates, `LinkedHashMap` and
  `LinkedHashSet` for insertion order, and `TreeMap` and `TreeSet` for key order.
  [ArrayView](../std/collections/arrayview.md) reads a slice without copying its elements.
  Its `Slice` method takes a start and a count. Array syntax uses an inclusive end index.
- Use `for in` over standard collections, records that declare `is Iterators.Iterable of [T]`,
  or compose [sequence cursors](../std/collections/sequences.md). Use `Iterators.Map` for one output per input.
  Use `Sequences.FilterMap` to skip absent results and `Sequences.FlatMap` to concatenate inner cursors.
  Use `Sequences.Scan` for running states and `Sequences.Fold` for the final state.
- Collections have value semantics: assigning a copy produces an independent value.

<!-- repository-only -->
The [control flow program](../../../tests/fpas/compiler/control.fpas) checks `while` loops, arithmetic, and short-circuit conditions.
The [array factory program](../../../tests/fpas/compiler/array_factories.fpas) uses `array.CreateFilled` and `array.Generate`.

Details: [primitive types](../language/basics/primitive-types.md),
[operators](../language/basics/operators.md), [loops](../language/control-flow/loops.md),
and [collections](../language/types/collections.md).
<!-- /repository-only -->

## Check a loop

Count values that meet the threshold. Compare the expected count with the final binding.

```pascal run
program AgentBasics;

uses Std.Console as Console;
uses Std.Test.Assert as Assert;

begin
  const Values: array of int64 := [2, 4, 6];
  var Count: int64 := 0;
  for Value: int64 in Values do
    if Value >= 4 then
      Count := Count + 1;
    end if;
  end for;

  Assert.Equal(2, Count);
  Console.WriteLn('ok');
end program;

```

```text stdout
ok
```
