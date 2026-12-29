# Values, effects and type inference

Use three questions when you read an expression. Which type does the context require?
Who can change the value? Which operations can the call perform?

## What does the compiler infer?

Write the type of every binding, parameter, function result and record field.
The compiler uses these declarations when it checks expressions.

| Expression | Source of type information |
| --- | --- |
| `const Small: uint8 := 7;` | The annotation selects the integer width. The literal must fit. |
| `const Names: array of string := [];` | The annotation supplies the element type of the empty array. |
| `const Name: option of string := None;` | The annotation supplies the missing payload type. |
| `const Copy: Box of string := Box(Value := 'A');` | Both the field and the expected record type identify the type argument. |
| `const Larger: int64 := MaxValue(2, 4);` | The arguments and expected result constrain the generic routine. |

Without an expected type, whole numbers default to `int64` and fractional literals to `float64`.
Use a [checked conversion](basics/primitive-types.md#conversions) between fixed numeric types.
See [generic records](types/generics.md#store-two-element-types) and [generic routines](functions/generic-routines.md).

## Which changes reach the caller?

A value parameter gives the routine a read-only value. A local `var` can hold an independent copy.
A [writable argument](functions/var-parameters.md) gives the callee exclusive access to caller storage for the call.

```pascal run
program Changes;

uses Std.Console as Console;
uses Std.Text.Format as Format;

procedure ReplaceFirst(var Items: array of int64; Value: int64);
requires Items.Length() > 0;
ensures Items[0] = Value;
begin
  Items[0] := Value;
end procedure;

begin
  var Current: array of int64 := [3];
  const Earlier: array of int64 := Current;
  ReplaceFirst(var Current, 9);

  Console.WriteLn(Format.Int64(Earlier[0], Format.Radix.Decimal));
  Console.WriteLn(Format.Int64(Current[0], Format.Radix.Decimal));
end;

end program;

```

```text stdout
3
9
```

The saved array still contains 3. This [value guarantee](basics/variables.md#value-semantics-and-assignment)
also applies to ordinary records and dictionaries. It does not specify when the runtime allocates storage.
Copying a [C pointer](../std/interop-c.md) copies the address. Both pointers can refer to the same memory.

A [resource](error-handling/resources.md) has one owner. Pass it by value for a synchronous borrow.
Use `using const` to release it on scope exit. You cannot copy an owner into a second binding.

## Which effects are allowed?

A function returns a value. The declaration alone gives no purity guarantee.
An ordinary function can write output or change a `var` argument.
For example, calling a logging function twice can print two lines even when both results are equal.

| Context | Rule |
| --- | --- |
| [Nested routine or closure](functions/closures.md#capture-rules) | Capture immutable local values and value parameters. You cannot capture writable locals or writable parameters. Only an [immediate anonymous callback](functions/closures.md#callback-lifetimes) can borrow a resource from its enclosing scope. |
| [Pure function](functions/pure.md) | Depend only on admitted inputs. The checker verifies imported promises and [generic callbacks](functions/pure.md#generic-callbacks). It rejects mutable globals and writable parameters. |
| [Contract](functions/contracts.md#restrictions-and-failures) | Use read-only conditions. Host I/O, mutable global writes, writable arguments and `try` are prohibited. |
| [Parallel initializer](concurrency/parallel.md#io-and-shared-state) | Local changes and supported reads are allowed. The compiler checks called routines transitively and rejects external writes. |

## How deep can a call chain grow?

Named routines in one scope can call each other regardless of declaration order.
A [recursive type](types/recursive.md#finite-values) needs a way to construct a finite value.
This rule does not bound the number of calls that visit it.
Use a [loop](control-flow/loops.md) or an explicit work list for input of unknown depth.
Do not rely on tail-call elimination.

[Language](README.md) · [Functional programming](../functional/README.md)
