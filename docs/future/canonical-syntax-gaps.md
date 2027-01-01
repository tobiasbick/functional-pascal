# Canonical syntax gaps

This page records syntax inconsistencies and duplicate spellings that reduce agent reliability.
The [handbook](../pascal/README.md) describes implemented behavior.
The [grammar](../specs/grammar.ebnf) defines the accepted syntax.
Every FPAS syntax change requires explicit project owner approval; see [agent-friendly tooling review](agent-reviews.md).

## Anonymous closures

Named routines end their header with `;` before `begin` and end their body with `end function;` or `end procedure;` ([declarations.fpas](../../src/fpas/compiler/compiler/syntax/declarations.fpas)).
Anonymous closures omit both `;` after the header and `;` after `end function` or `end procedure` ([expressions.fpas](../../src/fpas/compiler/compiler/syntax/expressions.fpas), [grammar.ebnf](../specs/grammar.ebnf), [closures.md](../pascal/language/functions/closures.md)).

Two extra closure rules create avoidable exceptions:

- Nested routine declarations inside anonymous closures place two `function` headers together with different semicolon rules ([closures.fpas](../../tests/fpas/compiler/closures.fpas)).
- Immediately invoked closures (`end function(6)` and `end procedure(var Counter)`) appear only in tests.

Proposed canonical closure form:

```text
function(N: int64): string; begin
  return Describe(N);
end function;
```

Open work:

- Require `;` after every closure header before `begin` and after `end function;` or `end procedure;` in the parser, formatter, grammar, and handbook.
- Define how `end function;` and `end procedure;` interact with enclosing statement terminators, commas, and closing parentheses so bindings and calls do not require `;;`.
- Reject nested routine declarations inside anonymous closures; declare named helper routines before the enclosing `begin`.
- Remove immediately invoked closure calls (`end function(...)` and `end procedure(...)`).
- Keep one closure form without a second shorthand syntax.

## String interpolation, formatting, and output

Four overlapping paths build or write formatted text:

1. `$"..."` string interpolation ([interpolation.md](../pascal/language/basics/interpolation.md)) is the only string form that uses double quotes (`"` and `""`).
   It stays on one line and the parser lowers it to `Format.Text` ([interpolation.fpas](../../src/fpas/compiler/compiler/syntax/interpolation.fpas)).
2. `Format.Text` and `Format.TryText` ([format.md](../pascal/std/text/format.md)) use a compiler special case.
   That rule packs mixed array literals into `Std.Text.Format.Argument` ([collections.fpas](../../src/fpas/compiler/compiler/semantic/expressions/collections.fpas), [format.fpas](../../src/fpas/std/text/format.fpas)).
3. Manual `+` concatenation calls typed formatters such as `Format.Int64(Value, Format.Radix.Decimal)`.
4. `Console.Write` and `Console.WriteLn` accept one `Printable` argument ([console.md](../pascal/std/console.md)).

This split leaves a `Printable` gap.
`Console.WriteLn` prints any `Printable` value, including records, enums, arrays, and `distinct` types.
`$"..."` and `Format.Argument` accept only strings, `char`, `boolean`, numeric types, and `Complex`.

Proposed canonical form:

```text
Console.WriteLn($'Count: {N}, Price: {Price:F2}, Item: {MyRecord}');
```

Open work:

- Replace `$"..."` with `$'...'` so all FPAS strings use single quotes and `''` escapes.
- Support every `Printable` type in `$'...'` placeholders without a format code, matching `Console.WriteLn` output.
- Keep `$'...'` as the single standard way to build formatted text in source.
- Keep `Console.Write` and `Console.WriteLn` at one `Printable` parameter.
- Remove `Format.Text` from the public formatting workflow or keep it internal to lowering.
- Reserve `Format.TryText` for untrusted runtime patterns with `result` error handling.
- Reserve typed formatters in `Std.Text.Format` for explicit low-level formatting such as `RealStyle.RoundTrip`.

## Duplicate constraint, statement, and declaration forms

Five additional constructs provide duplicate spellings or split rules for one concept:

- **`where` operator synonyms:** `where T: operator +` and sibling operator requirements map directly to `Numeric`, `Integral`, `Equatable`, and `Comparable` in the parser ([types.fpas](../../src/fpas/compiler/compiler/syntax/types.fpas), [grammar.ebnf](../specs/grammar.ebnf)).
  Production code does not use them; only tests do ([constraints.fpas](../../tests/bootstrap/constraints.fpas)).
  Remove `operator <op>` constraints and require the named constraint family.
- **`panic` statement form:** [grammar.ebnf](../specs/grammar.ebnf) requires `panic(Expr);`, while [statements.fpas](../../src/fpas/compiler/compiler/syntax/statements.fpas) parses any expression like `discard` and `return`.
  Semantic analysis checks only that the operand has type `string` ([statements.fpas](../../src/fpas/compiler/compiler/semantic/statements.fpas)), so both `panic('msg');` and `panic 'msg';` pass.
  Enforce one canonical `panic` form in both grammar and parser (`panic(Expr);` or unparenthesized `panic Expr;`).
- **Built-in payload labels:** `Some`, `Ok`, and `Error` accept both positional syntax (`Some(Value)`) and a hardcoded `Value` label (`Some(Value := X)`) in expressions and patterns ([grammar.ebnf](../specs/grammar.ebnf)).
  Decide whether to restrict built-in single-payload wrappers to positional syntax only.
- **`library` declaration forms:** `library` accepts both a one-line base-name form without a closer (`library Foo 'foo';`) and an OS block ending with `end library;` ([declarations.fpas](../../src/fpas/compiler/compiler/syntax/declarations.fpas), [grammar.ebnf](../specs/grammar.ebnf)).
  Unify `library` on one declaration form or document the boundary clearly.
- **`where` clause placement and semicolons:** Type declarations place `where` before `=` without `;`.
  Routines place `where` after the header `;` with a trailing `;` ([declarations.fpas](../../src/fpas/compiler/compiler/syntax/declarations.fpas), [common-errors.md](../pascal/agents/common-errors.md)).
  Align `where` placement and terminator rules between types and routines.

## Deferred syntax review items

Five lower-priority inconsistencies remain open for later review:

- **Record construction and updates:** Record construction uses parentheses and commas (`Point(X := 1, Y := 2)`).
  Record updates use semicolons and a named closer (`P with X := 1; end with`).
- **Adjacent literal joining:** Single-quoted strings and character codes join without `+` (`'Hello'#13#10'World'`, [comments.md](../pascal/language/basics/comments.md)).
  Other string expressions use `+`.
- **Generic parentheses:** Single generic arguments omit parentheses (`Box of T`), while multiple arguments require them (`Pair of (K, V)`).
  Generic routines with multiple type parameters also place two parenthesized lists together (`function Map of (T, U)(...)`, [common-errors.md](../pascal/agents/common-errors.md)).
- **Unnamed closers:** `program` ends with `begin ... end; end program;`, and `repeat ... until Cond;` omits an `end ...;` closer ([grammar.ebnf](../specs/grammar.ebnf)).
- **Positional and named call arguments:** Calls, enum payloads, patterns, and annotations ([reflection.md](../pascal/std/reflection.md)) accept positional, named, and mixed arguments.
  Record construction requires named arguments.

[Future work](README.md)
