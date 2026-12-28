# Data display

Import `Std.Ui.Gui.Data` as `D` for column and list options.

## Selection and sorting

[Table](widgets/table.md) takes a rectangular array of views.
For a compound cell, put an avatar and a name in a [Group](widgets/group.md).
Set `Nav.TextStyle.NoWrap` for labels that must stay on one line.
Set `Tabular` for equal-width digits and `Width` to reserve a fixed width or share available space.
CUI scrolls the table horizontally when the columns do not fit.

A header click proposes a `D.Sort`. The table leaves row order to the application.
Set `Clearable := true` to cycle through both directions and then clear the sort.
When `Column = -1`, restore the source order. Keep `Clearable` when you store the new sort.
Map each selected display index to a record before sorting again.
Keep equal keys in their original order when sorting.

## Hierarchies and lists

Use [TreeNode](widgets/treenode.md) for a branch and [TreeLeaf](widgets/treeleaf.md) for a file.
Keep the selected file when its branch closes.
[Accordion](widgets/accordion.md) uses a separate open flag for each answer.

Use [StyledListItem](widgets/styledlistitem.md) for trailing text and a selection highlight.
[ReorderList](widgets/reorderlist.md) returns an index array. Keep the source items in their original order.
[VirtualList](widgets/virtuallist.md) calls the builder for the range that CUI requests.
Mapping child messages preserves this deferred evaluation.

## Implementation and tests

[Public options](../../../../../src/fpas/std/ui/gui/data.fpas) ·
[CUI imports](../../../../../src/fpas/std/ui/gui/data/native.fpas) ·
[Data widgets](../../../../../src/fpas/std/ui/gui/data/widgets.fpas) ·
[Input and scrolling tests](../../../../../tests/native/gui/datachecks.fpas) ·
[Behavior matrix](../behavior.md)
