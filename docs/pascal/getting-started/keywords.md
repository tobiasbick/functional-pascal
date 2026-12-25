# Keywords

FPAS keywords are case-sensitive. For example, `begin` is reserved and `Begin`
is an available identifier.

## Reserved keywords

| Category | Keywords |
| --- | --- |
| Programs and units | `program`, `unit`, `uses`, `public`, `library`, `external` |
| Declarations | `const`, `var`, `using`, `type`, `function`, `procedure`, `static`, `Self` |
| Type constructors | `record`, `union`, `enum`, `error`, `constraint`, `array`, `dict`, `option`, `result`, `distinct`, `opaque`, `cpointer`, `of`, `to` |
| Constraints | `where`, `Equatable`, `Comparable`, `Numeric`, `Printable`, `Error` |
| Values and variants | `true`, `false`, `Some`, `None`, `Ok`, `Error` |
| Statements & blocks | `begin`, `end`, `return`, `discard`, `panic`, `null`, `parallel`, `with` |
| Control flow | `if`, `then`, `elsif`, `else`, `case`, `when`, `for`, `downto`, `in`, `do`, `while`, `repeat`, `until`, `break`, `continue` |
| Operators & propagation | `and`, `or`, `not`, `xor`, `div`, `mod`, `shl`, `shr`, `is`, `try`, `cast` |
| Contracts | `requires`, `ensures` |

## Contextual words

These words have a special meaning in specific positions. You can use them as identifiers elsewhere.

- `Integral` names a built-in [type constraint](../language/types/generics.md#type-constraints).
- `operator` introduces a [generic operator requirement](../language/types/constraints.md#operator-requirements).
- `escaping` marks a [callback parameter](../language/functions/closures.md#callback-lifetimes) that the routine can store, return or schedule.
- `length` specifies the element count of a [fixed array](../language/types/arrays.md#fixed-arrays).
- `as` introduces a unit alias in `uses Qualified.Name as Alias;` and a target
  type in `cast Value as Type`.
- `release` marks a record's cleanup procedure, for example `release procedure Close(Self: T);`.
- `windows`, `linux` and `macos` select candidate files in a [library declaration](../language/functions/c-imports.md).
  See [native targets](../program-structure/projects/native-targets.md) for the systems that can build programs.
- `name` introduces the C symbol name in `external Library name 'symbol';`.
- `annotation` opens and closes an annotation type. `typeinfo` selects a type's
  reflection descriptor. See [Annotations and reflection](../std/reflection.md).
- `range` introduces the bounds of a [subrange type](../language/types/subranges.md).
- `cpu` introduces a [parallel block's CPU budget](../language/concurrency/parallel.md#cpu-budget).

## Special symbols

- `_` is the wildcard in `case` and `is`. Names such as `_Cache` and
  `item_count` are valid identifiers.
- `@` introduces an annotation application such as `@Test.Fact`.

The [keyword table](../../../src/fpas/compiler/compiler/source/scanner/tokens.fpas)
defines the reserved spellings. The [grammar](../../specs/grammar.ebnf) shows where each word applies.

See [Hello world](hello-world.md) for a complete program.
