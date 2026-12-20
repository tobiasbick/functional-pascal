# Records and methods

Records are nominal product types with value semantics:

```pascal fragment=declarations
type Point = record
  public X: int64 := 0;
  public Y: int64 := 0;

  public static function Origin(): Point;
  begin
    return Point(X := 0, Y := 0);
  end function;

  public function Shift(Self: Point; Dx: int64; Dy: int64): Point;
  begin
    return Self with
      X := Self.X + Dx;
      Y := Self.Y + Dy;
    end with;
  end function;
end record;
```

## Construction, defaults, and updates

- Construct a record with named fields that you can access, as in `Point(X := 1, Y := 2)`.
- Fields with default initializers (`:= Expr`) may be omitted; `Point()` uses
  all defaults. Explicitly supplied fields evaluate in written order, followed
  by omitted defaults in declaration order.
- Record update (`Base with Field := Value; end with`) produces a new copy with
  the listed fields replaced. At least one field override is required.
  If no field changes, use `Base` directly. Omit the entire `with` block.
- A record update cannot copy a resource record.
- Fields of a `var` record binding can also be mutated in place (`P.X := 10;`).
- A record field or method is private unless its declaration says `public`.
- All code in the unit or program that declares the record can access its private members.
  This includes free routines and methods of other records.
- Importing units and programs can access only members marked `public`.
  This rule also applies to named constructor arguments and field overrides in `with`.
- If a private field has no default, provide a public factory to construct the record from another unit.
  See [visibility](../../program-structure/units.md#visibility-public).

## Static, instance, and `release` methods

- **Static methods** (`static function` / `static procedure`) have no `Self`
  parameter and are called through the record type (`Point.Origin()` or
  `Geom.Point.Origin()` with a unit alias). Static methods can also be referenced
  without parentheses as callable values.
- **Instance methods** declare read-only `Self: EnclosingRecord` as their first
  parameter and are called on a record value (`P.Shift(2, 3)`). They cannot be
  called through the type name.
- Static and instance method names share one case-sensitive namespace per record.
- Record methods can declare their own type parameters with `of T` or `of (T, U)`.
- **Resource cleanup**: a record may declare at most one
  `release procedure Name(Self: EnclosingRecord);` (taking only `Self`, neither
  `static` nor generic). Such records (and aggregates containing them) become
  resources managed with `using const`. See [resources](../error-handling/resources.md).
- **Constraints**: `record is Shape, Named` declares that the record satisfies
  [user-defined constraints](constraints.md#satisfy-a-constraint). Implement each
  signature with a public, non-generic method. Match the static or instance
  form of the declaration.

The [record example](../../../../tests/fpas/compiler/records.fpas) builds and updates records. See [types](README.md) for generic record declarations.
See [recursive data types](recursive.md) for records that refer to themselves or to each other.

## C layout records

Apply `@C.Layout` from [Std.Interop.C](../../std/interop-c.md) to a record
that describes a C struct. Use a [C-compatible type](../../std/interop-c.md#c-compatible-types)
for each field. The compiler lays out fields in declaration order with the
padding and alignment of the target C ABI.

Use [`@C.Packed(N)` and `@C.Align(N)`](../../std/interop-c.md#annotations)
to match packing and alignment in the C declaration. A C layout record supports
static and instance methods. Type parameters and release procedures are invalid
on the record.

Pass the record to C by value or through a pointer. Use
[a C block](../../std/interop-c.md#blocks) to allocate memory and copy the
record between FPAS and C. A record with a flexible array member crosses the
C boundary through a typed pointer.

For `const char *` fields, use the pointer types and buffer lifetime rules
in [C string fields](../../std/interop-c.md#c-string-fields).

## C unions

Use `@C.Layout` and `union … end union` for a type whose members share C
storage. Each member starts at byte zero. The compiler rounds the largest
member size up to the union alignment. `@C.Packed` and `@C.Align` use the
same target rules as C layout records.

A union needs at least one field. It accepts only static methods. Its fields
cannot be flexible arrays.

Construct a union with one named member. The other bytes start at zero.
Read a member with `Value.Member` to interpret the current bytes as that
member type. An invalid C representation fails with `FP5206`. Update a
member with `Value with Member := Replacement; end with`. The bytes outside
that member stay the same.

Pass the union to C by value or through a pointer. Obtain a member address from a C
pointer with `Address.Member` in a unit or program that declares a library.

## Move a point

The update preserves the original and copies the field that the method leaves unchanged.

```pascal run
program Move;

uses Std.Console as Console;
uses Std.Text.Format as Format;

type Point = record
  public X: int64;
  public Y: int64;

  public function Right(Self: Point): Point;
  begin
    return Self with
      X := Self.X + 1;
    end with;
  end function;
end record;

begin
  const Start: Point := Point(X := 2, Y := 3);
  const Moved: Point := Start.Right();
  Console.WriteLn(Format.Int64(Start.X, Format.Radix.Decimal));
  Console.WriteLn(Format.Int64(Moved.X, Format.Radix.Decimal));
  Console.WriteLn(Format.Int64(Moved.Y, Format.Radix.Decimal));
end;

end program;

```

```text stdout
2
3
3
```
