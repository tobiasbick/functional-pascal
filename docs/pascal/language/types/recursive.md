# Recursive data types

A record field or an enum payload can refer to its enclosing type. It can
also refer to a type declared later in the same unit. The same rules apply
to generic types. Use the existing record and enum constructors to build
values from their children.

## Recursive views

```pascal run
program RecursiveView;

uses Std.Console as Console;

type View of [T] = enum
  Text(Value: T);
  Column(Children: array of View of [T]);
end enum;

function Count(Item: View of [string]): int64;
begin
  case Item of
    when View.Text(_):
      return 1;
    when View.Column(const Children: array of View of [string]):
      var Total: int64 := 0;
      for Child: View of [string] in Children do
        Total := Total + Count(Child);
      end for;

      return Total;
  end case;
end function;

begin
  const Screen: View of [string] := View.Column([View.Text('Title'), View.Text('Body')]);
  if Count(Screen) = 2 then
    Console.WriteLn('Two labels');
  end if;
end program;

```

```text stdout
Two labels
```

## Finite values

A recursive record needs a finite value for every field. A recursive enum
needs at least one variant whose fields can all hold finite values. An
empty array, an empty dictionary, `None`, or a base variant can end the
recursion. Place at least one such case in a cycle between types.

Generic applications must also produce a finite set of type layouts.
`View of [T]` can contain `View of [T]` again. A recursive reference to
`View of [array of T]` in each specialization keeps generating new layouts.

Recursive values follow the same construction, update, and structural
equality rules as other records and enums. The existing restrictions on
owned values and callables still apply.

[Record and enum execution fixture](../../../../tests/fpas/compiler/recursive_types.fpas) ·
[Native compiler tests](../../../../tests/fpas/compiler/conformance/language/generics.fpas) ·
[Stage 1 tests](../../../../tests/bootstrap/genericstests.fpas)
