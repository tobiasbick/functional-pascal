# GridEdit

Edit a grid cell.

![Data grid with GridEdit](../images/datagrid.png)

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

Use this editor inside a DataGrid cell. Set Id to a stable key and Value to the committed text.
Capacity includes the UTF-8 terminator. The default and maximum are 256 bytes.
Double-click the text or press Enter on the cursor row. Type a replacement.
Enter commits. Moving focus away commits changed text. Escape restores the original value.
Change receives the committed string. Store it on the record that owns the editor.

[Source](../../../../../../src/fpas/std/ui/gui/grid/widgets.fpas)
