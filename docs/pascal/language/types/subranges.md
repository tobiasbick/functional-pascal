# Subranges

A subrange restricts an `int64` or a transparent alias of `int64` to inclusive, constant bounds.
The lower bound must be less than or equal to the upper bound.
Each bound and each intermediate result must fit in `int64`. A boolean cannot serve as a bound.

```pascal fragment=declarations
type Percent = int64 range 0..100;

type Offset = int64 range -10..10;
```

The compiler checks literals at compile time. Assignment, parameter passing, `cast Value as Percent`, and counted loop bounds check dynamic values at runtime.
A value outside the range fails with `FP5101`. Arithmetic uses `int64` values.

A [counted loop](../control-flow/loops.md#counted-for) can use a subrange variable.
A [`case` over a subrange](../pattern-matching/exhaustiveness.md) requires unguarded coverage of every value.

The [domain-type example](../../../../tests/fpas/compiler/types_extra.fpas) uses subranges in casts and patterns.

[Types](README.md)

## Iterate over valid levels

Both endpoints belong to the subrange.

```pascal run
program Levels;

uses Std.Console as Console;
uses Std.Text.Format as Format;

type Brightness = int64 range 1..3;

begin
  for Level: Brightness := 1 to 3 do
    Console.WriteLn(Format.Int64(cast Level as int64, Format.Radix.Decimal));
  end for;
end;

end program;

```

```text stdout
1
2
3
```
