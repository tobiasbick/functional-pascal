# TreeCell

Expand a folder in a table.

![Data grid with TreeCell](../images/datagrid.png)

## Example

[View context](../README.md#example-context) · [Data grid](../grid.md)

```pascal fragment=gui-view
  const Sample: View := View.Table(
    'files', [D.Column(Title := 'Name')], D.Sort(), function(Value: D.Sort): string;
    begin
      return 'sort';
    end function, [
      [
        View.TreeCell(
          G.Node(Label := 'src', Open := Some(true)), function(Open: boolean): string;
          begin
            return if Open then
              'open'
            else
              'close'
            end if;
          end function
        )
      ]
    ], -1, None
  );
```

## Interaction and focus

Place the cell inside a table or grid row. Label supplies the text. Icon defaults to empty.
Depth starts at zero and adds 18 points per level. Open defaults to None for a leaf.
Pass Some with the current state for a branch. Click the arrow to toggle the branch.
Change receives the proposed boolean. The arrow has no separate keyboard focus.
Pass None as the final Table argument to disable row selection.

[Source](../../../../../../src/fpas/std/ui/gui/grid/widgets.fpas)
