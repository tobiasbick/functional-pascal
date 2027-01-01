# `option`, `result`, `try`, and `panic`

Use [Std.Functional.Options](../../std/functional/options.md) and [Std.Functional.Results](../../std/functional/results.md)
to chain callbacks, defer a fallback or collect values until the first absence or failure.

Pass one positional argument to `Some`, `Ok`, or `Error`.
In [patterns](../pattern-matching/syntax.md#pattern-forms), match that value by position too.
For example, `Ok(Some(42))` matches `when Ok(Some(const Value: int64)):`.

## `option of [T]`

- `Some(Value)` constructs a present value. The compiler infers `T` from `Value` or uses the expected `option of [T]` type.
- `None` constructs absence (no parentheses; requires an expected `option of [T]`
  type).
- Without parentheses, `Some` is a callable value when an expected
  `function(Value: T): option of [T]` signature is present.
- `Opt.Unwrap(): T` returns the `Some` payload. For `None`, it panics with
  `FP5103` and reports `Cannot unwrap None`.

## `result of [T, E]`

Use exactly two type arguments. The first is the success type and the second is the error type.
You can use a concrete type such as `string` for the error value.
If `E` is a type parameter, declare [`where E: Error;`](../types/generics.md#type-constraints).
Only error families satisfy that constraint.

- `Ok(Value)` constructs a success and `Error(Err)` constructs a failure.
  Both require an expected `result of [T, E]` type.
- Without parentheses, `Ok` and `Error` are callable values when an expected
  callable signature matches the payload and result types.
- Built-in methods on `result of [T, E]`:
  - `Res.IsOk(): boolean` — returns `true` for `Ok`, `false` for `Error`.
  - `Res.Unwrap(): T` — returns the `Ok` payload or aborts with `panic` (`FP5103`)
    on `Error`. The diagnostic shows a bounded preview of the error value.
    For an I/O error, the preview includes the variant and any OS error code.
- For expected error domains, declare an `error ... end error` family; see
  [enums and error families](../types/enums.md#error-families).

## Propagation with `try`

`try Expr` evaluates `Expr` once:

- On `result of [T, E]`: yields `T` for `Ok(T)`, or returns `Error(E)` from the
  enclosing function (which must return `result of [U, E]` with the same `E`).
- On `option of [T]`: yields `T` for `Some(T)`, or returns `None` from the
  enclosing function (which must return `option of [U]`).
- Returning from `try` runs active `using const` resource cleanups and `ensures`
  postconditions.
- `try` is not valid in procedures, program main blocks, contract clauses, or
  directly inside a `parallel` initializer.

## `panic`

Write `panic(Message);` with exactly one expression of type `string`.
Enclose the entire expression in parentheses, including any string concatenation.

```pascal fragment=body
  const Name: string := 'input';
  const Count: int64 := 3;
  if Count < 0 then
    panic('Invalid count for ' + Name);
  end if;
```

`panic` runs active resource cleanups in reverse acquisition order and stops execution with runtime diagnostic `FP5103`.
You cannot catch a panic or a runtime trap.

The [result example](../../../../tests/fpas/compiler/result_cases.fpas) matches success and failure. See [error handling](README.md) for cleanup on return.

## Report a missing value

Translate absence into a domain error once. Then use `try` to skip the greeting on failure.

```pascal run
program Welcome;

uses Std.Console as Console;

type InputError = error
  Missing;
end error;

function RequireName(Name: option of [string]): result of [string, InputError];
begin
  case Name of
    when Some(const Value: string):
      return Ok(Value);
    when None:
      return Error(InputError.Missing);
  end case;
end function;

function Greet(Name: option of [string]): result of [string, InputError];
begin
  const Value: string := try RequireName(Name);
  return Ok('Hello ' + Value);
end function;

begin
  Console.WriteLn(Greet(Some('Ada')).Unwrap());
  case Greet(None) of
    when Error(InputError.Missing):
      Console.WriteLn('name required');
    when Ok(const Text: string):
      Console.WriteLn(Text);
  end case;
end program;

```

```text stdout
Hello Ada
name required
```
