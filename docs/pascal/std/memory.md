# `Std.Memory`

Weak references to managed values. Import as `uses Std.Memory as Memory;`.

## Types

- `type Weak of [T]` refers to a value of type `T` without keeping it alive.
  ARC clears the cell when the target loses its last strong reference.
  Copies of a `Weak` share one cell, so they are cleared together. A value
  without its own heap object, such as an integer, stays reachable.

## Routines

- `function Weaken of [T](Value: T): Weak of [T];` — returns a weak reference to
  `Value`. `T` must not own its values. The compiler rejects owned types.
- `function Target of [T](Reference: Weak of [T]): option of [T];` — returns the
  target as a strong reference, or `None` if the target has expired.
  The runtime applies pending releases before it tries to acquire this reference.

The [native heap](../program-structure/compiler/native-heap.md#weak-references)
describes how ARC clears weak cells.

## Example

```pascal
program CacheDemo;

uses Std.Console as Console;
uses Std.Memory as Memory;

begin
  const Names: array of string := ['Ada', 'Grace'];
  const Cached: Memory.Weak of [array of string] := Memory.Weaken(Names);
  case Memory.Target(Cached) of
    when Some(const Found: array of string):
      Console.WriteLn(Found[0]);
    when None:
      Console.WriteLn('Expired');
  end case;
end program;

```

## Source

[Source](../../../src/fpas/std/memory.fpas) ·
[Weak reference fixture](../../../tests/native/runtime/weak_arc.fpas) ·
[ARC tests](../../../tests/native/runtime/memorytests.fpas)
