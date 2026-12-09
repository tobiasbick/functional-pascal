# Table

Use a table for a collection with columns, optional sorting and row selection. The gallery puts avatars and badges directly into cells. The [terminal table](../../tui/data-display/table.md) displays text cells.

![Table in the FPAS gallery](images/table.png)

## Example

```pascal
unit Docs.Ui.DataDisplay.Table;

uses Fpas.Ui.Elements as E;
uses Fpas.Ui.Widgets.Collections.Tables as W;

// Messages proposed by a sort header or selectable row.
public type Msg = variant
  // Apply the proposed sort to the model's rows.
  SortBy(Value: W.Sort);
  // Select the row with this stable ID.
  SelectPerson(Id: string);
end variant;

// Builds the table example.
// ## Parameters
// - `Rows`: Rows in the model's display order.
// - `Order`: Current sort from the model.
// ## Returns
// The widget for the application view.
public function View(Rows: array of W.Row of Msg; Order: W.Sort): E.Element of Msg;
begin
  return W.Table of Msg('people', [
    new W.Column('Name', Sortable := true),
    new W.Column('Status')
  ], Rows, Order, Msg.SortBy, Msg.SelectPerson);
end function;

end unit;
```

## Options and defaults

| Option | Default or requirement |
| --- | --- |
| `Columns` | Provide a heading per column. `Width` defaults to `Fill`, `Grow` to 1, `Align` to `Start`, and `Sortable` and `DescendingFirst` to false. |
| `Rows` | Pass the rows in display order with stable IDs and one cell per column. `Cell.Text` draws literal text. `Cell.Content` holds graphical children. |
| `Order / OnSort` | Both default to null. Pair the current Sort with a callback when using sortable headings. Column -1 means unsorted. |
| `OnSelect` | Optional callback receiving the row ID. The model sets each row's Selected flag. |
| `Group / OnFold` | Both default to null, for a data row. Set `Group` to make a [group header row](#group-rows). `OnFold` receives the proposed open state. |
| `Height` | Content fits all rows. Fill, Fixed, or Percent set a scroll viewport with a fixed header. |
| `Striped` | false. Enable to tint alternate rows. |
| `Compact` | false. Enable to reduce the minimum row height from 44 to 36 logical units. |
| `Plain` | false. Enable to omit the surface, border and rounded corners, for a table inside a card. Requires the graphical profile. |
| `Enabled` | true. Set to false to suppress header and row input. |

## Column layout

Use a fixed `Width` to reserve logical units for a column. Use `Percent`
to reserve a share of the inner width. Columns with `Fill` share the
remaining width according to `Grow`. The GUI table treats `Content` as `Fill`
for a column width.

When the table is too narrow for its columns, CUI scrolls the columns
horizontally. Use a horizontal wheel gesture or hold Shift while turning
a vertical wheel. CUI fades an edge with more columns beyond it. If `Height`
is `Content`, the table fits all rows. Set a viewport height to scroll the
rows vertically while keeping the heading row visible.

Column `Start` and `End` follow the surrounding reading direction. `Left`
and `Right` select physical edges. `Right` also enables tabular digits in
plain text cells. A cell with graphical children uses a row to lay them out.
Use the built-in string formatting functions before passing a value to `Cell.Text`.

## Interaction

Activate a sortable heading to propose a column and direction. Another
column proposes ascending order, or descending order when its `DescendingFirst`
is true, as for counts, sizes and dates. The sorted column proposes the
reverse order. Sort the rows in the update and pass them back with the new sort. Keep each row ID stable
across sorting so focus follows the row. Store selection by row ID in the model
to preserve the selected record. Use `HeaderId(Id, Index)` to address a heading
for focus.

Tab reaches sortable headings and selectable rows. Enter and Space activate
the focused control. Rows still show native hover when `OnSelect` is absent.

With a viewport height, return `Fpas.Ui.Gui.Scrolls.RevealRow of TMsg(Id, RowId)`
from the update that changes the selection. The next view scrolls the least
that shows the row from the previous layout; a visible row keeps its place.

## Group rows

A group header row puts a group's name and totals in the table's columns.
Set `Group` to true when the group is open and to false when it is closed.
Put the group's rows after the header only while the group is open. You can
sort the rows in each group as you like. The table draws a chevron before the
first cell, and the stripes start again after each header.

```pascal
unit Docs.Ui.DataDisplay.TableGroups;

uses Fpas.Ui.Elements as E;
uses Fpas.Ui.Widgets.Collections.Tables as W;

// Messages proposed by the group header.
public type Msg = variant
  // Show or hide the fruit rows.
  FoldFruit(Open: bool);
end variant;

// Builds a table with one group.
// ## Parameters
// - `FruitOpen`: Whether the fruit rows show.
// ## Returns
// The widget for the application view.
public function View(FruitOpen: bool): E.Element of Msg;
begin
  const Header: W.Row of Msg := new W.Row of Msg(
    'fruit', [(W.Cell of Msg).Text('Fruit'), (W.Cell of Msg).Text('2')],
    Group := FruitOpen, OnFold := Msg.FoldFruit
  );
  const Apple: W.Row of Msg := new W.Row of Msg(
    'apple', [(W.Cell of Msg).Text('Apple'), (W.Cell of Msg).Text('1')]
  );
  const Pear: W.Row of Msg := new W.Row of Msg(
    'pear', [(W.Cell of Msg).Text('Pear'), (W.Cell of Msg).Text('1')]
  );
  const Rows: array of W.Row of Msg := if FruitOpen then
    [Header, Apple, Pear]
  else
    [Header]
  end if;
  return W.Table of Msg('stock', [new W.Column('Name'), new W.Column('Count')], Rows);
end function;

end unit;
```

A click, Enter or Space proposes the other state through `OnFold`. Right
proposes open and Left proposes closed. In right-to-left layout, the two
arrows change roles. The terminal table uses Enter, Space and a click, and
shows ▾ for an open group and ▸ for a closed group.

A group header takes keyboard focus when it has `OnFold`, also in a table
without `OnSelect`. Without `OnFold`, the header shows its state and accepts
no input. A group header cannot be selected. Validation rejects a selected
header and an `OnFold` on a data row. Inspection reports the header with the
role `table-group` and its open state as the value. `RevealRow` scrolls to data
rows only.

Use a data grid to build rows of a large collection on demand. The row
factory maps each display position to its record and returns a stable row ID.

## See also

- [CUI widget inventory](../../../cui-widget-inventory.md#cui_table)
- [Widget API and types](../../../../src/Fpas.Ui/Widgets/Collections/Tables.fpas)
- [Gallery example](../../../../examples/ui/gui/gallery/Pages/Lists/Widgets/People.fpas)
- [Gallery update](../../../../examples/ui/gui/gallery/Pages/Lists/Update.fpas)
- [Virtual list](virtual-list.md)
- [Data grid](../data-grid/data-grid.md)
- [Data grid API](../../widgets.md#data-grid-filter-bar-and-tree-table)
- [Sizing](../../layout/sizing.md)
- [Data display](README.md)

## Source files

- [Descending-first and row reveal tests](../../../../tests/Fpas.Ui.Gui.Cui.Tests/Display/CuiTableOrderTests.cs)
- [Group row tests](../../../../tests/Fpas.Ui.Gui.Cui.Tests/Display/CuiTableGroupRowTests.cs)
- [PeopleTable.fpas](../../../../examples/ui/gui/gallery/Shared/PeopleTable.fpas) supplies the sample people, headings and stable sort to both galleries.

- `src/Fpas.Ui.Gui/Internal/Widgets/Collections/`
  - [Table.fpas](../../../../src/Fpas.Ui.Gui/Internal/Widgets/Collections/Table.fpas)
- `src/Fpas.Ui.Gui.Cui/Interop/Collections/`
  - [NativeMethods.Table.cs](../../../../src/Fpas.Ui.Gui.Cui/Interop/Collections/NativeMethods.Table.cs)
- `src/Fpas.Ui.Gui.Cui/Widgets/Collections/`
  - [CuiWindow.Table.Types.cs](../../../../src/Fpas.Ui.Gui.Cui/Widgets/Collections/CuiWindow.Table.Types.cs)
  - [CuiWindow.Table.cs](../../../../src/Fpas.Ui.Gui.Cui/Widgets/Collections/CuiWindow.Table.cs)
- `src/Fpas.Ui.Gui.Cui/native/widgets/collections/`
  - [table.c](../../../../src/Fpas.Ui.Gui.Cui/native/widgets/collections/table.c)
  - [table.h](../../../../src/Fpas.Ui.Gui.Cui/native/widgets/collections/table.h)
- `tests/Fixtures/gui-host/`
  - [GalleryTableContract.fpas](../../../../tests/Fixtures/gui-host/GalleryTableContract.fpas)
  - [TableGroupContract.fpas](../../../../tests/Fixtures/gui-host/TableGroupContract.fpas)
