# Contracts (`requires` and `ensures`)

Named functions, procedures, and record methods may declare preconditions
(`requires`) and postconditions (`ensures`) between the routine heading and any
nested declarations or `begin`:

```pascal fragment=declarations
function ClampPositive(Value: int64): int64;
requires Value >= 0;
ensures (ResultValue: int64): ResultValue >= 0;
begin
  return Value;
end function;
```

## Ordering and return binding

- Put [`where` clauses](../types/constraints.md#constrain-a-type-parameter)
  before the first contract. They restrict type arguments at compile time.
- All `requires` clauses must appear before `ensures` clauses.
- `requires` clauses execute in source order after arguments are bound and
  before the body starts.
- `ensures` clauses execute in source order after normal body completion (and
  after local resource cleanup). A returned `Error(...)` or `None` is a normal
  return for `ensures`, including a return from `try`.
- On functions, `ensures (Name: Type): Expr;` binds `Name` to the returned value
  for that clause. `Type` matches the function result. A parenthesized boolean
  such as `ensures (Flag);` has no result name. Procedures cannot bind a
  return value.
- If the body or cleanup fails at runtime, `ensures` clauses are skipped.

## Restrictions and failures

- Every clause must evaluate to `boolean`.
- A clause must be read-only. You cannot pass `var` arguments or use `try` in a clause.
- The compiler reports `FP3073` if a clause can perform host I/O, write to a mutable global,
  access raw memory, write an FPASM span or use [atomic operations](../../std/execution/atomics.md).
  The rule includes helper calls and callbacks. Pass a snapshot to the routine if a contract needs the value of a cell.
  For indirect calls, it checks possible targets with a matching [callable type](closures.md#callable-types).
  Renaming a parameter does not change the match.
- The first clause that evaluates to `false` aborts execution with runtime
  diagnostic `FP5104`.

The [contract tests](../../../../tests/fpas/compiler/conformance/language/contracts.fpas) check normal returns and failures. See [functions and procedures](README.md) for routine declarations.

## Check a return value

The caller supplies a nonnegative count. The function guarantees that the result fits the available capacity.

```pascal run
program Capacity;

uses Std.Console as Console;
uses Std.Text.Format as Format;

function Limit(Count: int64): int64;
requires Count >= 0;
ensures (Actual: int64): (Actual >= 0) and (Actual <= 10);
begin
  if Count > 10 then
    return 10;
  end if;

  return Count;
end function;

begin
  Console.WriteLn(Format.Int64(Limit(12), Format.Radix.Decimal));
end;

end program;

```

```text stdout
10
```
