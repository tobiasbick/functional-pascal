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

Routines (and anonymous closures) may declare nested `function` and `procedure`
helpers before `begin`. Anonymous closures appear directly in expressions:

```pascal fragment=body
  const Scale: function(
    Factor: int64
  ): function(X: int64): int64 := function(Factor: int64): function(X: int64): int64 begin
    return function(X: int64): int64 begin
      return X * Factor;
    end function;
  end function;
```

Closure expressions omit the trailing `;` on `end function` and `end procedure`.
The enclosing statement, declaration, or argument list supplies the terminator.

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
end;

end program;

```

```text stdout
Room A
Room B
```
