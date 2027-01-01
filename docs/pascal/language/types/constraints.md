# User-defined constraints

A constraint names a set of instance or static methods. A record satisfies a constraint
when its declaration lists the constraint in an `is` clause. A type parameter
can require a constraint. Generic code calls instance methods on a value and
static methods on the type parameter.

```pascal run
program Shapes;

uses Std.Console as Console;

// Values with an area.
type Shape = constraint
  function Area(Self: Shape): int64;
end constraint;

type Square = record is Shape
  public Side: int64;

  public function Area(Self: Square): int64;
  begin
    return Self.Side * Self.Side;
  end function;
end record;

function TotalArea of [Item](Items: array of Item): int64;
where Item: Shape;
begin
  var Total: int64 := 0;
  for Each: Item in Items do
    Total := Total + Each.Area();
  end for;

  return Total;
end function;

begin
  if TotalArea([Square(Side := 2), Square(Side := 3)]) <> 13 then
    panic('Unexpected area');
  end if;

  Console.WriteLn('area verified');
end program;

```

```text stdout
area verified
```

## Declarations

- Write `type Name = constraint ... end constraint;`. Add `of [T]` or
  `of [K, V]` to declare type parameters.
- A constraint contains signatures only. It has no fields, method bodies or annotations.
- Each instance method takes `Self` as its first parameter. Its type is the constraint
  with its own type parameters, such as `Self: Name of [T]`.
- Use `static function` or `static procedure` for a method without a receiver.
  Call it through the type parameter. The constraint name as a direct parameter
  or result type stands for the implementing record.
- A constraint method cannot declare type parameters.
- A constraint cannot be used as a variable type.

```pascal fragment=declarations
type Factory = constraint
  static function Create(Amount: int64): Factory;
end constraint;

function NewLike of [T](Value: T): T;
where T: Factory, Equatable;
begin
  const Empty: T := T.Create(0);
  if Value = Empty then
    return T.Create(1);
  end if;

  return Empty;
end function;
```

## Satisfy a constraint

- List the constraints after `record is`. Separate them with commas:
  `type Buffer of [T] = record is Iterators.Iterable of [T]`.
- Implement each method with the same name and static or instance form.
  It must be public and non-generic.
- The method signature must match the constraint signature. The record type
  replaces `Self`, and the clause arguments replace the type parameters of
  the constraint.
- The compiler checks the clause at the record declaration. A record cannot
  satisfy a constraint outside its own declaration.
- Only records can satisfy a user-defined constraint.

## Constrain a type parameter

- Write one `where` clause per constrained parameter. Start each clause on a new line and end it with a semicolon.
  Separate requirements with commas, as in `where T: Shape, Equatable;`. All requirements must hold.
- In a routine, put the clauses after the heading and before `requires` and `ensures`.
- In a [generic type](generics.md#type-constraints), put the clauses inside the `record`, `enum`, `error`, or `constraint` block.
  Put them after any `is` list and before the first member.
- A constraint can refer to another type parameter.
  For `of [Items, T]`, use `where Items: Iterators.Iterable of [T];`.
  The compiler infers `T` from the argument type’s `is` clause.
- List each constraint once per type parameter.
  Different parameters can each require `Numeric`.
- A generic body can call only the constraint methods on a value of a type
  parameter with a user-defined constraint. Operators such as `=` need a
  [built-in constraint](generics.md#type-constraints).
- A call through a constraint has no dynamic dispatch. The compiler
  specializes each generic routine for its type arguments.

## Operators in generic code

Name the [built-in constraint](generics.md#type-constraints) in the `where` clause.
Use the operator in the routine body.

```pascal fragment=declarations
function Add of [T](A: T; B: T): T;
where T: Numeric;
begin
  return A + B;
end function;
```

| Operator in the body | Constraint on the operands |
| --- | --- |
| `+`, `-`, `*` | `Numeric` |
| `div`, `mod`, `and`, `or`, `xor`, `shl`, `shr` | `Integral` |
| `=`, `<>` | `Equatable` |
| `<`, `>`, `<=`, `>=` | `Comparable` |

Use `div` for integer division. The `Numeric` constraint includes integers, so it cannot guarantee support for `/`.

## Iteration

A [`for in` loop](../control-flow/loops.md#for-in) accepts a record or a type
parameter that satisfies `Std.Collections.Iterators.Iterable of [T]`.
The loop calls `Iterate` once and advances the cursor that it returns.
See [Std.Collections.Iterators](../../std/collections/iterators.md).

## Tests

Both compilers [build and run the constraint program](../../../../tests/bootstrap/constraints.fpas).
The [test unit](../../../../tests/bootstrap/constraintstests.fpas) also checks
that both compilers reject invalid constraints with the same message.

See [generic data types](generics.md) for type parameters and built-in constraints.
