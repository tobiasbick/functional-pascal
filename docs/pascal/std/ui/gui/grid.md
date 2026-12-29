# Data grid

Import `Std.Ui.Gui.Grid` as `G`. Use a [FilterBar](widgets/filterbar.md) to collect choices and search text.
The application decides how to filter the data. Use a [DataGrid](widgets/datagrid.md) for a large result set.
Use a [Table](widgets/table.md) for a small set of rows.

## Row identity

Pass the total count and a function that builds cells for one display index.
Keep an array of record indices. Sort this array when the header changes.
Data grids and tree tables use `Data.Sort.Clearable`. If the column becomes −1, restore source order within each group.
Translate each display index through the array before you read or edit a record.
Use the record key in each [GridEdit](widgets/gridedit.md) ID.

CUI retains scroll offsets, column widths and the keyboard cursor.
The model owns the sort direction, row flags, filter values and committed names.
The flags refer to display indices. Remap them if selection must follow the record.
For folders, store each open flag and include children only when the parent is open.
Use [TreeCell](widgets/treecell.md) for the disclosure control.

On the web, [keyboard navigation](../../../program-structure/compiler/web-widgets.md#edit-grid-cells) uses the submitted rows and visible columns.
Use Enter or F2 to start editing. Escape discards the draft. Tab commits before moving to the next editor.

[Public types](../../../../../src/fpas/std/ui/gui/grid.fpas) ·
[CUI imports](../../../../../src/fpas/std/ui/gui/grid/native.fpas) ·
[Renderer](../../../../../src/fpas/std/ui/gui/grid/widgets.fpas) ·
[Native checks](../../../../../tests/native/gui/gridchecks.fpas)
