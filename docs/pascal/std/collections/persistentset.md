# Std.Collections.PersistentSet

Import with `uses Std.Collections.PersistentSet as Sets;`.
Use `Sets.Set of [T]` to keep versions of a set of distinct, non-owning `Comparable` values.

- `Empty()` returns an empty set. `Length(Items)` counts distinct values.
- `Contains(Items, Item)` tests membership.
- `Add(Items, Item)` returns a set that includes the item. Adding a duplicate keeps the original set.
- `Remove(Items, Item)` returns a set without the item. Removing a missing value leaves the set unchanged.
- `Items.Iterate()` returns a cursor in ascending order.

The set stores its keys in a [PersistentMap](persistentmap.md).
Membership tests and edits take logarithmic time. Earlier versions and their cursors remain valid.
Use [TreeSet](treeset.md) to update a set through `var`.

## Example

```pascal run
program KeepSelection;

uses Std.Collections.PersistentSet as Sets;
uses Std.Console as Console;

begin
  const Initial: Sets.Set of [string] := Sets.Empty();
  const Saved: Sets.Set of [string] := Sets.Add(Initial, 'tea');
  const Edited: Sets.Set of [string] := Sets.Add(Saved, 'coffee');
  Console.WriteLn(Sets.Length(Saved));
  for Item: string in Edited do
    Console.WriteLn(Item);
  end for;
end program;

```

```text stdout
1
coffee
tea
```

The [set tests](../../../../tests/fpas/std/collections/persistentset.fpas) check independent versions,
duplicates, removal and iteration order.

Source [Std.Collections.PersistentSet](../../../../src/fpas/std/collections/persistentset.fpas).
