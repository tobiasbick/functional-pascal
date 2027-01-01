# Functions, parameters and captures

Use these rules for routines, writable arguments, closures, generics, and contracts.
See the [agent reference](README.md) for other tasks.

## Declarations and calls

Declare `function Name(Params): ReturnType; ... begin ... end function;` or
`procedure Name(Params); ... begin ... end procedure;`. Separate parameters with
`;` and arguments with `,`. Supply arguments in declaration order.
Put positional arguments before named arguments, as in `Add(1, Right := 2)`.
Name each argument after the first named argument. Use labels to distinguish similar values.
Functions must return a value on every reachable normal path. Consume results or
write `discard Call(...);`.

Named routines are visible across their lexical scope, enabling mutual recursion.
Declare nested routines before the enclosing routine's `begin`.
Use `external` to bind a top-level routine to an exported C function.
Declare its library with `library Codec base 'codec'; end library;`.
For explicit file names, replace the `base` entry with one entry per operating system.
See [C imports](../language/functions/c-imports.md#library-declarations).

Use `cpointer of T` for a pointer to a C-compatible or opaque type. Use
`option of [cpointer of T]` when C can supply or accept a null pointer.
C imports also accept `string`, `option of [string]`, Windows `C.WString`, `var`
parameters of C-compatible types, `C.Float32Bits`/`C.Float64Bits`, and
`@C.SaveError` with `C.LastError()`. Import `Std.Interop.C` as `C` to describe
a C struct with `@C.Layout` or to allocate C memory with `C.Block of [T]`. See
[Std.Interop.C](../std/interop-c.md).

Use `; ...` after the fixed parameters of a variadic C binding. Pass explicitly
typed numeric arguments after the fixed ones. Check optional exports with
`C.Available(Binding)` and use `C.Open(Path)` with `using const` for a runtime
library path. [Variadic C calls](../language/functions/c-imports.md#variadic-c-calls)

Call a C function pointer through `cpointer of function(...): T` or
`cpointer of procedure(...)`. Use `C.Callback(Routine)` to pass a named
routine to C. Keep non-owning callback context alive with `C.Pin` and
retrieve it in the callback with `C.Recall`. See
[callbacks and context](../std/interop-c.md#callbacks-and-context).

Declare a `library` only when an `external` routine or data constant in the
same program or unit references it. Raw C operations, `C.Callback`,
`C.Element`, C function pointer calls, and C field addresses (`Pointer.Field`)
do not require a `library` declaration. `fpas lint` reports unused `library`
declarations as `unused-library`.

## `var` parameters (exclusive borrows)

Value parameters are read-only. A `var` parameter borrows a caller's writable
variable, record field, or array/dictionary element (`Increase(var Count)` or
`Increase(Value := var Count)`). Writes take effect immediately.

Two `var` arguments in one call must not overlap (same location or parent/child).
Statically provable overlaps fail at compile time. Dynamic indexed overlaps
fail at runtime (`FP5102`). Resources cannot be passed as `var` parameters.

## Callables, closures and generics

Callable types are `function(Name: T): R` and `procedure(Name: T)` (optional `var`
on parameters). Named arguments use the labels in the callable's static type.
Parameter labels do not affect callable type compatibility.

Pass named routines, static record methods, `Some`/`Ok`/`Error`, `string.FromCodePoint`,
`array.CreateFilled`, or `array.Generate` as callable values (the last two and payload
constructors use an expected callable type).

Write `function(...): R; begin ... end function` or `procedure(...); begin ... end procedure`.
The enclosing statement or list supplies the next delimiter. Use one `;` for a binding.
Pass a closure as an argument or bind it to a name before you call it.
Declare local helper routines in a named routine. Nested routines and closures capture immutable
enclosing value bindings by value. They cannot capture mutable bindings.
Call callback parameters directly or forward them to nonescaping parameters.
Use `Action: escaping procedure()` to store or return a callback.
Only immediate anonymous callbacks can borrow resources. See [callback lifetimes](../language/functions/closures.md#callback-lifetimes).

Declare type parameters with `of [T]` or `of [T, U]` after the routine
name. Constraints include `Equatable`, `Comparable`, `Numeric`, `Integral`, `Printable`,
`Error`, and [user-defined constraints](../language/types/constraints.md) such as
`where Items: Iterators.Iterable of [T];`. The compiler infers type arguments from the call arguments, receiver,
and expected return type. Nested routines can also declare type parameters.
After the heading and before contracts, write one `where` clause per constrained parameter.
Start each clause on a new line and end it with a semicolon.
Separate requirements with commas, as in `where T: Shape, Equatable;`.
Use [named constraints](../language/types/constraints.md#operators-in-generic-code) such as `where T: Numeric;` for addition or `where T: Integral;` for `mod`.

Pass a function to defer work. Use `function(): result of [A, E]` to start work in a [task scope](../std/execution/tasks.md).

## Pure functions

Use [`pure function`](../language/functions/pure.md) on a declaration or function type when the result depends only on input values.
Pass external inputs, such as a timestamp, as arguments. Keep captures immutable.
An ordinary function variable loses the guarantee even if it holds a pure function.
For `Arrays.Map`, `Filter` and `Fold`, pass the pure function directly or supply a checked inline function.
Use `FP3076` to trace the rejected operation. Use `FP3077` to find an invalid declaration or writable parameter.

## Contracts

Named routines declare `requires Expr;` preconditions first.
Postconditions use `ensures Expr;` or `ensures (ResultName: Type): Expr;`.
Place both before nested declarations and `begin`.
Clauses are read-only `boolean` expressions without host I/O, `var` arguments, or `try`.
A false clause fails at runtime (`FP5104`).

<!-- repository-only -->
The [routine program](../../../tests/fpas/compiler/routines.fpas) exercises calls and early returns.
The [closure program](../../../tests/fpas/compiler/closures.fpas) shows named and anonymous functions.

Details: [declarations](../language/functions/declarations.md),
[`var` parameters](../language/functions/var-parameters.md),
[closures](../language/functions/closures.md),
[generic routines](../language/functions/generic-routines.md), and
[contracts](../language/functions/contracts.md).
<!-- /repository-only -->

## Check a callable argument

Pass a nested routine by name. It captures the immutable parameter of the enclosing function.

```pascal run
program AgentFunctions;

uses Std.Console as Console;
uses Std.Test.Assert as Assert;

function Twice(F: function(X: int64): int64; Start: int64): int64;
begin
  return F(F(Start));
end function;

function AddTwice(Step: int64; Initial: int64): int64;
  function Add(X: int64): int64;
  begin
    return X + Step;
  end function;

begin
  return Twice(Add, Initial);
end function;

begin
  Assert.Equal(12, AddTwice(5, 2));
  Console.WriteLn('ok');
end program;

```

```text stdout
ok
```
