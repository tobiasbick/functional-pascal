# Exhaustiveness and coverage

Both `case` statements and `case` expressions enforce identical exhaustiveness
and coverage checks.

## Closed vs open domains

| Scrutinee type | `else` clause | Exhaustiveness requirement |
| --- | --- | --- |
| `enum`, `error` family | **Forbidden** | Every variant and all nested payload combinations covered |
| `option of T` | **Forbidden** | Both `Some(...)` and `None` covered |
| `result of (T, E)` | **Forbidden** | Both `Ok(...)` and `Error(...)` covered |
| `boolean` | **Forbidden** | Both `true` and `false` covered |
| Subrange (`Low..High`) | **Forbidden** | Every integer in `Low..High` covered |
| Integer (`int8`..`uint128`), `char`, `string` | **Required** | `else` covers remaining values |
| `distinct T` with integer, string or boolean base | Follows `T` | Follows `T` |

Use comparisons in an `if` expression for floating-point or `decimal` values, including distinct types with those bases.

## Guards, duplicates, and overlaps

- **Guards do not count toward coverage**: an arm with `if Guard` never marks
  its pattern as covered; an unguarded fallback arm is still required.
- The compiler checks nested variants and `boolean` payloads across all arms.
  For `option of boolean`, the labels `Some(true)`, `Some(false)` and `None` cover every value.
  For an integer payload such as `uint8`, use a binding or `_` to cover all remaining values.
- **Redundant labels are rejected**: if a label or range is already completely
  covered by earlier unguarded arms (including combinations of adjacent ranges),
  the compiler rejects it (`Case label is already covered`).
- **Partial overlaps**: partially overlapping ranges or patterns are allowed and
  evaluated in written top-to-bottom order.
- **Inverted ranges**: `High..Low` with `High > Low` is rejected at compile time.

The [pattern tests](../../../../tests/fpas/compiler/conformance/language/patterns.fpas) cover missing variants and repeated labels. See [pattern matching](README.md) for label syntax.

## Cover every possible input

The two ranges cover the entire declared type. Removing either arm leaves valid values without a result.

```pascal run
program Marks;

uses Std.Console as Console;

type Mark = int64 range 1..5;

begin
  const Grade: Mark := 4;
  case Grade of
    when 1..2:
      Console.WriteLn('repeat');
    when 3..5:
      Console.WriteLn('pass');
  end case;
end;

end program;

```

```text stdout
pass
```
