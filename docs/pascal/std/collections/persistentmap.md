# Std.Collections.PersistentMap

Import with `uses Std.Collections.PersistentMap as Map;`.
Use `Map.Table of (K, V)` to keep several versions of an ordered map.
Keys must implement `Comparable`. Use non-owning keys and values.

| Operation | Result |
| --- | --- |
| `Empty()` | An empty table |
| `Length(Items)` | Number of keys |
| `Contains(Items, Key)` | Whether the key exists |
| `TryGet(Items, Key)` | `Some(Value)` for a match or `None` for a missing key |
| `Set(Items, Key, Value)` | A table with a new or replaced entry |
| `Remove(Items, Key)` | A table without this key, or the input if the key was absent |
| `Items.Iterate()` | A cursor over [TreeMap.Entry](treemap.md) values in ascending key order |

Every update returns a table. You can update any earlier version and keep using its cursors.
The AVL tree shares unchanged subtrees between versions. Lookups and updates take logarithmic time.
An edit rebuilds at most a logarithmic number of nodes, including rotations. Length takes constant time.
A cursor keeps its version alive and uses a stack proportional to the tree height.

Use [TreeMap](treemap.md) for in-place updates through `var`.
Compare memory use with the [snapshot benchmark](../../program-structure/cli/benchmarks.md#retained-snapshots)
if you keep many versions. Use [PersistentSet](persistentset.md) for keys alone.

## Example

```pascal run
program EditPrice;

uses Std.Collections.PersistentMap as Map;
uses Std.Console as Console;

begin
  const Initial: Map.Table of (string, int64) := Map.Empty();
  const Old: Map.Table of (string, int64) := Map.Set(Initial, 'tea', 3);
  const NewPrice: Map.Table of (string, int64) := Map.Set(Old, 'tea', 4);
  Console.WriteLn(Map.TryGet(Old, 'tea').Unwrap());
  Console.WriteLn(Map.TryGet(NewPrice, 'tea').Unwrap());
end;

end program;

```

```text stdout
3
4
```

The [map tests](../../../../tests/fpas/std/collections/persistentmap.fpas) compare mixed edits with `TreeMap`
and check branches, cursors and sorted updates.

Source [Std.Collections.PersistentMap](../../../../src/fpas/std/collections/persistentmap.fpas).
