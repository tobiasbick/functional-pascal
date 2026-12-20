# Domain types

## Type aliases

A type alias names an existing type. A binding of the alias type can use a value of the original type directly.
An alias can name a type that you declare later.
If a chain of aliases leads back to itself, the compiler reports `FP3024` even if you never use the aliases.
Use a [recursive record or enum](recursive.md) to define a recursive data structure.

```pascal fragment=declarations
type Count = int64;

type NameList = array of string;
```

## `distinct` types

Use a [distinct type](distinct-types.md) when two values with the same representation must have different types.

## Subrange types

Use a [subrange](subranges.md) to check integer bounds at assignment or conversion.

The [language example](../../../../tests/fpas/compiler/types_extra.fpas) uses aliases, distinct values, and subranges.

[Types](README.md)

## Choose a type for each field

An alias accepts the original string. The identifier needs an explicit conversion. The percentage has inclusive bounds.

```pascal run
program Progress;

uses Std.Console as Console;
uses Std.Text.Format as Format;

type Caption = string;

type JobId = distinct int64;

type Percent = int64 range 0..100;

begin
  const Title: Caption := 'Import';
  const Job: JobId := cast 12 as JobId;
  const Done: Percent := 75;
  Console.WriteLn(Title);
  Console.WriteLn(Format.Int64(cast Job as int64, Format.Radix.Decimal));
  Console.WriteLn(Format.Int64(cast Done as int64, Format.Radix.Decimal));
end;

end program;

```

```text stdout
Import
12
75
```
