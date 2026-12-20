# `if` / `elsif` / `else`

## `if` statements

An `if` statement requires `boolean` conditions, nonempty branch bodies, and a
named `end if;` closer:

```pascal fragment=score
  if Score >= 90 then
    Console.WriteLn('A');
  elsif Score >= 80 then
    Console.WriteLn('B');
  else
    null;
  end if;
```

- Every statement in each branch ends with `;`, including the last statement
  before `elsif`, `else`, or `end if;`.
- Each branch introduces its own lexical scope; bindings declared in a branch do
  not escape it.
- Empty branches are rejected; write `null;` for a no-op branch.
- `else if ...` starts a nested `if` statement that requires its own `end if;`.

## `if` expressions

In expression position, `if` produces a value and requires an `else` branch:

```pascal fragment=count
  const Label: string := if Count = 0 then
    'empty'
  elsif Count = 1 then
    'one'
  else
    'many'
  end if;
```

- Each branch is a single expression (no `;` inside branches, and no `;` on `end if`
  itself — the enclosing statement or declaration supplies `;`).
- Only the selected branch executes.
- All branches must agree on one type (resolved through expected type context
  when available).
- To start an access statement with a value-producing `if`, parenthesize it:
  `(if Flag then ProcA else ProcB end if)();`.

The [expression tests](../../../../tests/fpas/compiler/conformance/language/expressions.fpas) cover missing branches and incompatible result types. See [control flow](README.md) for loops.

## Classify a reading

The first condition that holds determines the output. Zero belongs to the middle branch.

```pascal run
program Temperature;

uses Std.Console as Console;

begin
  const Degrees: int64 := 0;
  if Degrees < 0 then
    Console.WriteLn('below zero');
  elsif Degrees = 0 then
    Console.WriteLn('zero');
  else
    Console.WriteLn('above zero');
  end if;
end;

end program;

```

```text stdout
zero
```
