# Fix a diagnostic

Save each failing example as `main.fpas`. Read the first diagnostic and inspect the indicated expression.
Run `fpas doc` with the reported code, for example `fpas doc FP3100`.

## Match the initializer to the binding

Run `fpas check main.fpas` on this source.

```text
program Example;

begin
  const Count: int64 := '3';
end;

end program;
```

The compiler reports `FP3100` with `expected int64, found string`.
See [local binding diagnostics](../program-structure/cli/diagnostics.md#check-a-local-binding) for the JSON fields and a missing type example.
The quotes make the literal text. Remove them to supply a number.

```pascal run
program Example;

uses Std.Console as Console;

begin
  const Count: int64 := 3;
  Console.WriteLn(Count);
end;

end program;

```

```text stdout
3
```

## Use the return value

Run `fpas build main.fpas ./example` on this source.

```text
program Example;

function Double(Value: int64): int64;
begin
  return Value * 2;
end function;

begin
  Double(3);
end;

end program;
```

Both the [source check](../program-structure/cli/checking.md) and the build report `FP3040`
because the call discards a function result implicitly.
Use the result in another expression. If only a side effect matters, write `discard` explicitly.

```pascal run
program Example;

uses Std.Console as Console;

function Double(Value: int64): int64;
begin
  return Value * 2;
end function;

begin
  Console.WriteLn(Double(3));
end;

end program;

```

```text stdout
6
```

Run `fpas run main.fpas` after each correction and compare the output.
For a program that compiles but returns a wrong value, [inspect a failing test](../getting-started/first-project.md#find-an-incorrect-total).

[Diagnostics](../program-structure/cli/diagnostics.md) · [Tools](README.md)
