# DataGrid

Sort and select virtual rows.

![Data grid with DataGrid](../images/datagrid.png)

## Example

[View context](../README.md#example-context) · [Data grid](../grid.md)

```pascal fragment=gui-view
  const Sample: View := View.DataGrid(
    G.Options(
      Id := 'tasks',
      Columns := [G.Column(Title := 'Name')],
      Count := 1,
      Height := Layout.Extent.Fixed(160.0),
      Value := G.State(Selected := [false])
    ),
    function(Index: int64): array of View;
    begin
      return [
        View.GridEdit(
          G.Editor(Id := 'task', Value := 'Review'), function(Value: string): string;
          begin
            return Value;
          end function
        )
      ];
    end function,
    function(Value: G.State): string;
    begin
      return if Value.Selected[0] then
        'selected'
      else
        'clear'
      end if;
    end function
  );
```

## Interaction and focus

Pass a stable ID, one through 32 columns and a nonnegative row count.
Width and height default to fill. The default row height is 40 points. Column width defaults to 150 points.
Use Right for numbers, Fixed to prevent dragging and Priority to hide columns on narrow screens.
Higher priorities disappear first. Zero keeps a column visible. Striped alternates row colors.
Use Sortable to enable a header. DescendingFirst reverses the initial direction.
Return one view per column from Row. Use Group for multiple controls in a cell. Do not nest grids.

Pass an empty Selected array to disable selection. Otherwise supply one flag per row.
HideChecks removes the checkbox column. Click a row or use Shift and Ctrl to change the selection.
Tab focuses the grid. Use arrows to move and Space to toggle. Ctrl+A selects all. Escape clears.
Set receives a `G.State` when the selected rows or sort order change. Apply the order in your model.
Set `State.Sort.Clearable` to let a third click restore column −1. Rebuild the display indices in source order without discarding edited records.

[Source](../../../../../../src/fpas/std/ui/gui/grid/widgets.fpas)
