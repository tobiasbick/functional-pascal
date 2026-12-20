# Variables and bindings

FPAS has three binding forms, each requiring an initializer:

| Form | Mutability | Allowed locations |
| --- | --- | --- |
| `const Name: T := Expr;` | Immutable value | Program/unit top level, statements, `parallel` blocks |
| `var Name: T := Expr;` | Reassignable value | Program/unit top level, statements |
| `using const Name: T := Expr;` | Scoped resource owner | Statements only |

Each declaration repeats its keyword (`const`, `var`, or `using const`).

## Type annotations

Every `const`, `var`, and `using const` binding writes `: Type` before `:=`.
The rule covers program bindings, unit bindings, statement bindings, and
`parallel` bindings.

```pascal fragment=body
  const Count: int64 := 42;
  var Ratio: float64 := 0.5;
  const Items: array of int64 := [1, 2, 3];
```

An empty array `[]`, an empty dictionary `[:]`, `None`, `Ok(...)`, or
`Error(...)` uses that binding type as its expected type.
A callable payload constructor (`Some`, `Ok`, `Error`) and a callable array
factory (`array.CreateFilled`, `array.Generate`) do the same.

## Value semantics and assignment

Scalars, records, enums, arrays, dictionaries, `option`, and `result` values
have value semantics: copying a binding gives an independent value, and later
mutation of a `var` binding does not affect copies.

Assignment (`:=`) targets a `var` binding, a `var` parameter, or a writable
field or element. Writable integers also support
[bit and slice assignment](operators.md#bits-and-slices).

## Lexical scopes and shadowing

- Routine bodies, `begin ... end;` blocks, `if`/`elsif`/`else` branches,
  `case` arms, and loop bodies each introduce a lexical scope.
- Give each local binding a distinct name. It must differ from visible values,
  routines, type names, and unit aliases. This rule covers built-in types and
  type parameters. It applies to loop variables, patterns, `parallel` bindings,
  `using const`, and named `ensures` results.
- The compiler reports a conflict at the binding name and asks you to rename it.
  For an enum named `Response`, use `var Step: Response := Response.Quit;`.
- Local `type` declarations are not allowed; types are declared at program or
  unit top level.

## Top-level initialization order (`FP3041`)

- Units initialize once in dependency order before the importing unit or program.
- Within a unit or program, top-level `const` and `var` bindings initialize in
  source order.
- A global initializer may call a routine or capture a value only when every
  global directly or transitively accessed by that routine is already
  initialized. Unsafe or unprovable initialization dependencies are rejected at
  compile time (`FP3041`).
- A routine can use a global that the source declares later. Case labels can use
  later global constants.
- Globals cannot hold resource values.

The [initialization tests](../../../../tests/fpas/compiler/conformance/language/initialization.fpas) check direct and transitive reads. See [basics](README.md) for value types.

## Keep an earlier value

Reassigning the counter leaves the saved value unchanged.

```pascal run
program Snapshot;

uses Std.Console as Console;
uses Std.Text.Format as Format;

begin
  var Count: int64 := 3;
  const Before: int64 := Count;
  Count := Count + 1;

  Console.WriteLn(Format.Int64(Before, Format.Radix.Decimal));
  Console.WriteLn(Format.Int64(Count, Format.Radix.Decimal));
end;

end program;

```

```text stdout
3
4
```
