# Declarations and calls

## Routine declarations

Give parameters and unqualified routine declarations names distinct from visible
types and unit aliases. This includes `var` and anonymous routine parameters.
See [lexical scopes](../basics/variables.md#lexical-scopes-and-shadowing).

```pascal fragment=console-declarations
function Add(Left: int64; Right: int64): int64;
begin
  return Left + Right;
end function;

procedure Log(Message: string);
begin
  if Message.Length() = 0 then
    return;
  end if;

  Console.WriteLn(Message);
end procedure;
```

- Every parameter declares its own `Name: Type`; parameters are separated by `;`.
- Parameter lists always require parentheses `()`, even when empty.
- Value parameters are read-only inside the routine.
- Named routines in the same lexical scope are mutually visible regardless of
  declaration order.

## Returns and `discard`

- Use `return Expr;` to return a value. If control can reach `end function;` without a value, the compiler reports `FP3030`.
- A call to a routine that always panics or loops forever ends the caller's path.
  A [`try` expression](../error-handling/option-result.md#propagation-with-try) can return `None` or `Error` before a later `panic`.
  The caller must handle the path after that call.
- Procedures may exit early with bare `return;` or fall through to `end procedure;`.
- Calling a function as a standalone statement is a compile-time error; either
  consume the value or explicitly write `discard Call(...);` (which evaluates
  the expression and releases any owned temporary result).

## Positional and named calls

Separate arguments with `,`. Use positional arguments, named arguments, or
both in the same call.

```pascal fragment=add
  const A: int64 := Add(1, 2);
  const B: int64 := Add(Right := 2, Left := 1);
  const C: int64 := Add(1, Right := 2);
```

- A named argument selects its parameter. A positional argument selects the
  first parameter that has no argument yet.
- Arguments evaluate in written order. Each parameter can receive one argument.
- A call through a callable value uses the names from its static callable type.
  See [callable types](closures.md#callable-types).

The [call fixture](../../../../tests/fpas/compiler/named-arguments.fpas) checks mixed calls,
callable parameter names, and evaluation order. See [functions and procedures](README.md)
for parameter modes and contracts.

## Call a function by name

The first argument selects the second parameter. The positional argument fills the remaining slot.

```pascal run
program Address;

uses Std.Console as Console;

function Join(First: string; Last: string): string;
begin
  return First + ' ' + Last;
end function;

begin
  Console.WriteLn(Join(Last := 'Smith', 'Ada'));
end;

end program;

```

```text stdout
Ada Smith
```
