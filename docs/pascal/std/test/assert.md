# `Std.Test.Assert`

`Std.Test.Assert` uses the language's structural equality and ordering rules.
`Equal` and `CloseTo` take the expected value first. Failed assertions stop the
current case and report the first failure. [`Std.Test`](../test.md) marks the
routines that the [test runner](../../program-structure/cli/testing.md) executes.

| Check | Routines |
| --- | --- |
| Boolean and explicit failure | `IsTrue`, `IsFalse`, `Fail` |
| Values and ordering | `Equal`, `NotEqual`, `GreaterThan`, `LessThan`, `InRange`, `NotInRange`, `CloseTo` (`float64`, absolute tolerance) |
| Arrays | `Empty`, `NotEmpty`, `Count`, `Single`, `Contains`, `DoesNotContain`, `All`, `Any` |
| Dictionaries | `ContainsKey`, `DoesNotContainKey`, `EmptyDictionary`, `NotEmptyDictionary` |
| Strings | `EmptyText`, `NotEmptyText`, `ContainsText`, `DoesNotContainText`, `StartsWith`, `EndsWith` |
| Options and results | `IsSome`, `IsNone`, `IsOk`, `IsError` |
| Predicate | `Satisfies` |

When `Equal` fails, the text report shows the assertion call's file, line,
and source when available. It prints the expected value first and the actual
value second. Strings appear in quotes. Arrays, records and variants show
their contents. LF and CRLF start new lines aligned with the first line of the value.
Literal backslashes remain escaped. Each operand preview marks omissions with `...` after up to
2048 bytes or at 24 nested levels.

Use `IsError` or `Equal` to check a returned error value. A `panic` is a runtime
failure of the current test case.

Source [Std.Test.Assert](../../../../src/fpas/std/test/assert.fpas).
The [assertion tests](../../../../tests/fpas/std/test/suite.fpas) exercise matching and failing assertions.
