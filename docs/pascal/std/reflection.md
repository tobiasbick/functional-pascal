# `Std.Reflection`

The [reflection test program](../../../tests/fpas/compiler/reflection/main.fpas)
checks exact member names and runtime annotations.

Import `Std.Reflection` for `.typeinfo` and annotation policies. Declare an annotation
with `type Name = annotation` and put `@Name` before the declaration it describes.
Public annotation types can be imported and applied as `@Alias.Name`.

```pascal run
program Routes;

uses Std.Console as Console;
uses Std.Reflection as Reflect;

@Reflect.Retention(Reflect.RetentionPolicy.Runtime)
@Reflect.Target([Reflect.ElementType.Method])
type Route = annotation
  Value: string;
  Verb: string := 'GET';
end annotation;

type Users = record
  @Route(Value := '/users', Verb := 'GET')
  public static function List(): string;
  begin
    return 'users';
  end function;
end record;

function RouteFor(MethodName: string): option of [Route];
begin
  const Handler: Reflect.MethodInfo := try Users.typeinfo.GetMethod(MethodName);
  return Handler.GetAnnotation(Route.typeinfo);
end function;

begin
  case RouteFor('List') of
    when Some(const Metadata: Route):
      Console.WriteLn(Metadata.Verb + ' ' + Metadata.Value);
    when None:
      null;
  end case;
end program;

```

```text stdout
GET /users
```

`@Route('/users')` passes the first declared element, `Value`, and uses the
default for `Verb`. Supply elements in declaration order. You can omit elements that have defaults.
Put positional arguments before named arguments, as in `@Route('/users', Verb := 'POST')`.
Omit parentheses when an annotation has no arguments, as in `@Reflect.Repeatable`.

Element types are `string`, `boolean`, and `int64`. Values and defaults are
literals. Apply `@Reflect.Repeatable` to an annotation type to allow multiple
applications to the same declaration.

`@Reflect.Target` restricts an annotation to a subset of `TypeDeclaration`,
`Field`, `Method`, and `Routine`. By default, it can be applied at all four sites.
`Source` is the default retention and validates the annotation at compile time.
Use `Runtime` to make the annotation available through a runtime descriptor.
`GetAnnotation(Route.typeinfo)` returns the first runtime annotation of that type
or `None` if the site has none. The argument must be an annotation type literal,
which determines the element type of the returned `option`.
`GetAnnotations(Route.typeinfo)` returns all applications in declaration order.

## Type and member descriptors

- `TypeName.typeinfo` produces a `TypeInfo`. Use `GetName()` and `GetId()` for
  the qualified name and linked type ID. You can name a concrete generic
  instance with a type alias and use `.typeinfo` on that alias.
- `GetFields()` and `GetMethods()` enumerate record members marked `public`.
  See [record visibility](../language/types/records.md).
  `GetField(name)` and `GetMethod(name)` use exact names and return
  an `option`. Method discovery covers ordinary instance and static methods.
- `FieldInfo.GetTypeId()` identifies the field type. `MethodInfo.IsStatic()`,
  `GetReturnTypeId()` and `GetParameterTypeIds()` describe a method. The
  parameter list excludes `Self`. A procedure has return type ID `0`.
- All three descriptors support `GetAnnotation(AnnotationType.typeinfo)`.
  Compare IDs within the current linked program using another `.typeinfo.GetId()`.

Type annotations require declarations with their own identity, such as a record,
enum, or distinct type. Members of a generic record can carry annotations, which
are available on reflected concrete instances.

## Annotated routines and bound calls

`Reflect.GetRoutines()` enumerates free routines with runtime annotations in the
root project's units. A runtime annotation makes the routine available in this
catalog, including private routines. For standalone sources the catalog covers
the compiled program and its linked units. `RoutineInfo.GetName()`, `GetSource()`
and `GetSignatureId()` identify a routine. Use the annotation lookup methods to
read its metadata.

`RoutineInfo.AsCallable(Action.typeinfo)` returns `option of [Action]` when `Action`
is a callable type. A routine with an incompatible signature gives `None`.
The lookup checks [purity](../language/functions/pure.md) even when the machine representations match.
An ordinary type accepts a pure routine. A pure type requires a verified pure routine.
Nested function types must match exactly. Parameter names can differ.

To bind arguments, declare an annotation with no elements. Apply
`@Reflect.Retention(Reflect.RetentionPolicy.Runtime)`,
`@Reflect.Target([Reflect.ElementType.Routine])`, and `@Reflect.BindArguments`
to the annotation type.

Each application supplies arguments to the annotated procedure, which must use
value parameters. The compiler checks the call and emits a `procedure()`
that evaluates the arguments and calls the procedure.
`RoutineInfo.GetBindings(AnnotationType.typeinfo)` yields the bound callables in
declaration order with their argument text and source location. Combine it with
`@Reflect.Repeatable` to bind several calls, as in [`Std.Test`](test.md).

Source [Std.Reflection](../../../src/fpas/std/reflection.fpas).
