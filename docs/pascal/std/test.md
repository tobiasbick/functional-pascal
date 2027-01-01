# `Std.Test`

Import `uses Std.Test as Test;`. Put annotations on non-generic routines in the
test project's own units. `Std.Test` discovers private and public tests through
[`Std.Reflection`](reflection.md). Run the discovered cases with
[`fpas test`](../program-structure/cli/testing.md). Check values with
[`Std.Test.Assert`](test/assert.md). Drive interactive executables with
[`Std.Test.Terminal`](../program-structure/cli/terminal-testing.md). Use
[`Std.Test.Gui`](ui/gui/host.md#verification) to draw views inside an active CUI test frame.
Use [`Std.Test.Property`](test/property.md) for deterministic property-based testing,
shrinking, JSON replay, and fresh-process confirmation. Use
[`Std.Test.Simulation`](test/simulation.md) for deterministic in-memory clocks,
randomness, files, paired network links, and cooperative scheduling.

```pascal test
unit Tests.Math;

uses Std.Test as Test;
uses Std.Test.Assert as Assert;

@Test.Fact('Zero is neutral')
procedure ZeroIsNeutral();
begin
  Assert.Equal(7, 7 + 0);
end procedure;

@Test.Theory(Name := 'Addition', Comment := 'Covers both signs')
@Test.InlineData(2, 3, 5)
@Test.InlineData(2, -3, -1)
procedure AddsValues(Left: int64; Right: int64; Expected: int64);
begin
  Assert.Equal(Expected, Left + Right);
end procedure;

@Test.Theory('Computed cases')
function ComputedCases(): array of Test.TestCase;
begin
  const Input: int64 := 2 + 3;
  return [
    Test.MakeCase(
      'add zero', procedure();
      begin
        Assert.Equal(Input, Input + 0);
      end procedure
    )
  ];
end function;

end unit;

```

A fact is a parameterless procedure. Use `@Test.Fact`, `@Test.Fact('Name')`, or
`@Test.Fact(Name := 'Name', Comment := 'Details')`. The default display name is
the qualified routine name. The JSON report includes comments when supplied.

A theory with `@Test.InlineData` is a procedure with value parameters. Each row
runs as a separate test. The compiler checks the arguments as an ordinary
call to the annotated procedure. Use positional or named arguments, literals,
or FPAS expressions. Argument expressions evaluate when the row runs.

A theory can also be a parameterless function returning `array of Test.TestCase`.
Use `Test.MakeCase` to name each `procedure()` value, as in `ComputedCases`.

Provider functions generate and name cases during discovery and again in the
process for their selected case. Keep providers deterministic and free of
side effects. Use the case closures for test execution.

Add `@Test.TimeLimit(Milliseconds)` to a fact or theory that cannot finish
within the default limit of a project run. Each case of that routine gets at
least `Milliseconds`. A higher limit from the runner stays in effect.
`Milliseconds` must be positive, and the routine must also have `@Test.Fact`
or `@Test.Theory`. Discovery fails otherwise.

```pascal test
unit Tests.Archive;

uses Std.Test as Test;
uses Std.Test.Assert as Assert;

@Test.Fact
@Test.TimeLimit(600000)
procedure BuildsTheCompleteArchive();
begin
  Assert.IsTrue(true);
end procedure;

end unit;

```

Source [Std.Test](../../../src/fpas/std/test.fpas).
