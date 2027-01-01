# Std.Collections.Tree

Import with `uses Std.Collections.Tree as Tree;`.
Use `var Items: Tree.Arena of [string] := Tree.Empty();` for an empty arena.

`Leaf(var Items, Value)` adds a node with no children.
`Append(var Items, Value, Left, Right)` adds a node with optional child
identifiers. Children must already belong to the arena.
Each call returns a `NodeId`. Keep its identifier with that arena
or one of its snapshots.

`TryGet(Items, Id)` returns the node or `None` if the index is absent.
A node has public `Value`, `Left`, and `Right` fields.
`Set(var Items, Id, Value)` changes the value and keeps the child links.
`Length` counts arena nodes.
`PreOrder(Items, Root)` returns values in root-left-right order.
`Set` and `PreOrder` require an existing node.
A referenced child appears once for each link followed during traversal.
Use a [sorted map](treemap.md) when you need key lookup in a balanced tree.

Source [Std.Collections.Tree](../../../../src/fpas/std/collections/tree.fpas).
