# Closures and callable values

## Callable types

Callable types specify parameter modes, names, types, and (for functions) a
return type:

```pascal fragment=declarations
type Transform = function(Value: int64): int64;

type Mutator = procedure(var Target: int64);
```

- Named calls use the parameter names in the static type of the callable value.
  Callable types must match in parameter modes, parameter types, [callback lifetimes](#callback-lifetimes) and result types.
  Parameter names can differ.
- Dictionary keys cannot contain callable values.

## First-class callable values

The following expressions evaluate directly to callable values (without
parentheses):

- Named top-level routines and nested routines
- Static record methods (`Point.Create`)
- `string.FromCodePoint` (`function(Code: int64): string`)
- Built-in payload constructors `Some`, `Ok`, and `Error` (with an expected
  callable signature matching payload and wrapper types)
- Built-in array factories `array.CreateFilled` and `array.Generate` (with an expected
  callable signature matching count, second parameter, and `array of T` return)

Creating a routine reference does not execute its body.

## Nested routines and anonymous closures

End the header of an anonymous function or procedure with `;`. Start its body with `begin`.
Only named routines can declare local helper routines before `begin`.
A closure can return another closure.

```pascal fragment=body
  const Scale: function(
    Factor: int64
  ): function(X: int64): int64 := function(Factor: int64): function(X: int64): int64;
  begin
    return function(X: int64): int64;
    begin
      return X * Factor;
    end function;
  end function;
```

The closure expression ends at `end function` or `end procedure`.
The enclosing construct supplies the next delimiter.
Use one `;` to end a binding or a return statement.
In an argument list or array, use `,` between elements and close the list with `)` or `]`.

Pass a closure directly to another routine. To call the closure yourself, bind it to a name first.
Parentheses around the closure do not permit an immediate call.
You can still call a function returned by another routine, as in `Scale(3)(4)`.

```pascal run
program DoubleNumbers;

uses Std.Collections.Arrays as Arrays;
uses Std.Console as Console;

begin
  const Doubled: array of int64 := Arrays.Map(
    [1, 2, 3], function(N: int64): int64;
    begin
      return N * 2;
    end function
  );
  Console.WriteLn(Doubled);
end program;

```

```text stdout
[2, 4, 6]
```

## Capture rules

- Nested routines and anonymous closures capture immutable enclosing value
  bindings (`const` locals and value parameters) **by value** (snapshot at
  closure creation / call time).
- Transitive captures across multiple nesting levels (including generic nested
  routines) are supported automatically.
- A closure cannot capture a `var` binding or a `var` parameter.

## Callback lifetimes

A callback value parameter is nonescaping by default.
Call it directly or forward it to another nonescaping callback parameter.
An anonymous closure in either position can borrow a live resource or an enclosing nonescaping callback.
The same rule applies through synchronous calls. A stored closure or nested routine cannot capture that borrow.

Use `escaping` after the colon when a routine stores, returns or schedules a callback.
The modifier applies to a callable value parameter, including a named callable type.
It is part of the enclosing callable signature. A caller cannot remove it by assigning the routine to another callable type.
An escaping callback cannot capture a borrowed resource.

```pascal fragment=declarations
procedure Invoke(Action: procedure());
begin
  Action();
end procedure;

function Keep(Action: escaping procedure()): procedure();
begin
  return Action;
end function;
```

For example, a lazy iterator stores its transform for later calls.
An eager operation can invoke the transform before it returns.

The [closure example](../../../../tests/fpas/compiler/closures.fpas) captures routine parameters. See [functions and procedures](README.md) for parameter modes.

## Return a nested function

The returned function retains the prefix after the outer call returns. Pass the routine name without parentheses.

```pascal run
program Labels;

uses Std.Console as Console;

function PrefixWith(Prefix: string): function(Name: string): string;
  function Apply(Name: string): string;
  begin
    return Prefix + Name;
  end function;

begin
  return Apply;
end function;

begin
  const Label: function(Name: string): string := PrefixWith('Room ');
  Console.WriteLn(Label('A'));
  Console.WriteLn(Label('B'));
end program;

```

```text stdout
Room A
Room B
```
