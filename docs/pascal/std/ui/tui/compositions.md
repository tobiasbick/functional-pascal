# Terminal view helpers

Import `Std.Ui.Tui.Views` as `Views`. These functions compose standard views or return display text.
Keep the selected row, the query and the edit buffer in your model.

## Panels and navigation

`Panel(Body, Label, Width, Height, Ink)` draws a rounded frame.
Width includes the two sides. Reserve two extra rows for the title and lower border.
If Height is zero or negative, the panel shows only those two rows.
`ScrollPanel` adds Count, Visible and Offset to the panel arguments. It shows the visible range on the right border.
Use `Scrollbar(Count, Visible, Offset, Height)` for a separate rail. Offset is the first visible item index.
The rail uses a heavy line for the visible range. It disappears when all items fit.
`ScrollPanel` uses the offset only to draw the rail. Build `Body` from the visible items.
After a resize, keep the first visible index between zero and `max(0, Count - Visible)`.
`MenuItem(Id, Label, Width, Active, Action, Ink)` returns a link. The marker and `Ink` identify the active item.
The host inverts the focused link. Use a style without inversion for `Ink` to keep focus visible.

[View context](README.md#example-context)

```pascal fragment=tui-view
  const Entry: View := Views.MenuItem('jobs', 'Jobs', 16, true, 'open', Tui.Style());
  const Sample: View := Views.Panel(Entry, ' Menu ', 18, 1, Tui.Style());
```

`Matches(Labels, Query)` returns the original indices in order. It ignores case for ASCII letters.
Use `Move(Cursor, Count, Rows, Key)` for arrows, Home, End, Page Up and Page Down.
Rows is the page size. If Count is zero, Move returns zero. Check Count before indexing.

`Tab(Id, Caption, Action, Active, Ink)` marks the active tab with a dot and an underline.
The marker stays visible when keyboard focus moves to another control.

![Active Overview tab and keyboard shortcuts below the preview](images/navigation.png)

## Status bar

`WithStatus(Body, Width, Items, Surface, KeyStyle)` adds one row below the body.
Reserve that row when sizing the body. Pass the available width in terminal cells.
`Surface` styles the background and labels. `KeyStyle` highlights the keys.

Put the most important shortcuts first in the array of `Views.StatusItem` records.
Each item has a `Label` and an optional `Key`. Omit the key for a readout such as a page number.
Set `Right` to true to place an item at the right edge. The bar skips entries that do not
fit and continues looking for shorter ones on either side.

## Forms and tables

Use [Editor.Field](editor.md#show-a-field) to show a labeled field, caret and selection.
Keep the draft in your model and apply text and navigation events with `Editor.Apply`.
`Check(Value, Caption)` returns the caption with an `[x]` or `[ ]` prefix.
Use a link for a checkbox or radio option. A link keeps the marker aligned with the label above it.

![A checkbox, radio options and a searchable team list](images/selection.png)

![A table with the current row, sort order and selection count](images/data.png)

`Cell(Value, Size)` pads text or clips it with an ellipsis. Size counts display cells.
The cell omits line breaks and other zero-width clusters to keep the value on one row.
`TableRow(Columns, Current, Selected)` adds the cursor and selection markers before the fields.
Pass an array of `Views.ColumnValue` records. Omit Width for an unpadded last column.

## Meters and charts

`Progress(Percent, Width)` limits the value to 0 through 100. Width includes the percentage.
A heavy line shows progress. A thin line shows the remaining distance.
`HorizontalBar(Amount, Peak, Width)` returns filled cells without a label.
`Sparkline(Values, Peak)` returns one cell per sample. Both return empty text for a nonpositive peak.
`Bar(Fraction)` maps a fraction to a vertical block. `Shade(Value, Peak)` returns a heatmap cell.

![Daily build totals with bars, a sparkline and shaded cells](images/visualization.png)

[Source](../../../../../src/fpas/std/ui/tui/views.fpas) ·
[Tests](../../../../../tests/fpas/std/ui/tui/compositions.fpas) · [Terminal handbook](README.md)
