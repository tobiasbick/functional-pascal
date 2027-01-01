# Std.Functional.Functions

Import with `uses Std.Functional.Functions as Functions;`.

`Compose(First, Second)` returns a function that takes one argument.
If `First` maps `T` to `M` and `Second` maps `M` to `U`, the result maps `T` to `U`.
Construction calls neither function. Each invocation calls `First` once and passes its result to `Second` once.
Named arguments keep this order.

Both functions escape. They can retain captured values after the creating routine returns.
They cannot retain a borrowed parameter or a callback that must finish before the routine returns.
The returned function has an ordinary function type, even if both inputs are pure.
In a `pure` routine, pass each named pure callback directly to an operation such as [Options.Map](options.md).

## Example

```pascal run
program ReadLetter;

uses Std.Console as Console;
uses Std.Functional.Functions as Functions;

function Letter(Code: int64): string;
begin
  return string.FromCodePoint(Code);
end function;

function Label(Text: string): string;
begin
  return 'Letter ' + Text;
end function;

begin
  const Describe: function(Item: int64): string := Functions.Compose(Letter, Label);
  Console.WriteLn(Describe(65));
end;

end program;

```

```text stdout
Letter A
```

The [library tests](../../../../tests/fpas/std/functional/functions.fpas) check captures and call order.
The [compiler tests](../../../../tests/fpas/compiler/conformance/language/functioncomposition.fpas)
check escape and purity rules across units.

Source [Std.Functional.Functions](../../../../src/fpas/std/functional/functions.fpas).
