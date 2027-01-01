# Patterns, errors and resources

Use these rules to match values, propagate errors, and release owned resources.
See the [agent reference](README.md) for other tasks.

## Pattern matching (`case` and `is`)

`case Expr of when Pattern: ... end case;` evaluates `Expr` once and runs the
first matching arm. Comma-separated labels share an arm; guards follow the arm
label list (`when Shape.Circle(const R: float64) if R > 0:`).

- Bind payload values with `const Name: Type`. Use the matched value's type.
  Ignore values with `_`. Bare names are compile-time constants.
  Parenthesize compound constant expressions as in
  `when (MaxU64 - 1):`.
- Match `Some`, `Ok`, and `Error` with one positional pattern, as in `when Ok(Some(const X: int64)):`.
  For each user-defined enum or error variant, use positional patterns or name every field.
- Integers of all widths, subranges, characters, strings and fieldless enums
  support inclusive ranges `Low..High`. Scalar guard bindings use
  `when const N: int64 if N > 0:`.
- **Exhaustiveness**: `enum`, `error`, `option`, `result`, `boolean`, and
  subranges must be exhaustively covered by unguarded arms and **forbid `else`**.
  Integer, `char` and string cases **require `else`**. `distinct` follows its base type.
- `case` expressions return a value; each arm is `when ...: Expr;` (and optional
  `else Expr;` for open types).
- `Value is Pattern` returns `boolean` and uses nonbinding patterns.

## `option`, `result`, `try` and `panic`

- Use [Options](../std/functional/options.md) or [Results](../std/functional/results.md) for `Map`, `AndThen`, deferred `OrElse`, `Zip`, `Collect` and `Traverse`.
  `Results.MapError` converts an error family. Match a fresh owned result directly to transfer its success.
- `option of [T]`: `Some(Value)` (infers `T` or uses expected type) and `None`
  (needs expected type). `Opt.Unwrap(): T` returns the value or panics on `None`.
- `result of [T, E]`: `Ok(Value)` and `Error(Err)` (need expected type).
  Use `Res.IsOk(): boolean` to check for success. `Res.Unwrap(): T` panics and prints the error value on `Error`.
  For structured I/O errors, use `Fs.ErrorName(Cause)` and `Fs.Describe(Operation, Path, Cause)`.
- Pass one positional argument to `Some`, `Ok`, or `Error`.
  Without parentheses, they work as callable values when
  an expected callable signature is present.
- `try Expr` unwraps `Some`/`Ok` or returns `None`/`Error` from the enclosing
  routine (which must return a compatible `option`/`result` type).
- Write `panic(Message);` with one string expression in parentheses.
  The program runs active resource cleanups and stops with `FP5103`.

## Resources (`using const` and `release procedure`)

A record with a `release procedure` (or an aggregate containing one) is a resource.
Acquire it with `using const Name: Handle := MakeResource();`. Passing it to a routine
borrows it synchronously. You can also pass an owned field directly, as in
`Pipes.CloseStream(Pair.Write)`. Keep the record alive for the entire call.
Compile-time checks reject copies, storage in globals
or dictionary keys, escaping captures, and returns of a `using` binding. A dictionary
can own resource values. Factories may
return newly constructed unborrowed resources directly (including through `Ok`, `Some`,
or `array.Generate`). Active `using` bindings release in reverse acquisition
order on normal exit, `return`, `try`, `break`, `continue`, or runtime failure.

To convert an error and keep an owned success value, match the factory call directly in a `case` statement.
Use one unguarded `when Ok(const H: Handle):` arm that ends with `return Ok(H);`.
Earlier calls in that arm can borrow `H`. An early return releases it.
In `ensures`, use `not R.IsOk() or (R.Unwrap().Id = Expected)` to check a field without taking ownership.

<!-- repository-only -->
The [option program](../../../tests/fpas/compiler/option_cases.fpas) matches nested payloads.
The [resource cleanup program](../../../tests/fpas/runtime/resource-cleanup.fpas) observes release order.

Details: [pattern syntax](../language/pattern-matching/syntax.md),
[exhaustiveness](../language/pattern-matching/exhaustiveness.md),
[option & result](../language/error-handling/option-result.md), and
[resources](../language/error-handling/resources.md).
<!-- /repository-only -->

## Check both option paths

Use a present value for the calculation and an absent value for the early return.

```pascal run
program AgentPatterns;

uses Std.Console as Console;
uses Std.Test.Assert as Assert;

function Twice(Input: option of [int64]): option of [int64];
begin
  const Value: int64 := try Input;
  return Some(2 * Value);
end function;

begin
  Assert.Equal(8, Twice(Some(4)).Unwrap());
  Assert.IsNone(Twice(None));
  Console.WriteLn('ok');
end program;

```

```text stdout
ok
```
