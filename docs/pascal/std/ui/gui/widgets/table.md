# Table

Sort columns and select a row.

![Data display with Table](../images/data.png)

## Example

[View context](../README.md#example-context) · [Data display](../data.md)

```pascal fragment=gui-view
  const Sample: View := View.Table(
    'people',
    [D.Column(Title := 'Name', Sortable := true)],
    D.Sort(Column := 0),
    function(Value: D.Sort): string;
    begin
      return 'sort';
    end function,
    [[View.Text('Aiko Tanaka')]],
    0,
    Some(
      function(Index: int64): string;
      begin
        return 'select';
      end function
    )
  );
```

## Interaction and focus

Use a stable ID and at least one column. Supply one view per cell. Use `Group` to combine controls.
Columns share free space by default. Set `Right` for right alignment. Only `Sortable` headers change the sort.
Pass `-1` for no selection or no sort column. Click or focus a sortable header or row and press Enter.
Pass None for Choose to disable row selection. Pass Some with a handler to enable it.
The handlers receive a `D.Sort` or a zero-based row index. Sort the data in the model.
Set `D.Sort(Clearable := true)` to return to column −1 after both directions. Restore the original row order at that point.
Store the record identity before changing the order. The sample uses one string message per action.

[Source](../../../../../../src/fpas/std/ui/gui/data/widgets.fpas) ·
[Native tests](../../../../../../tests/native/gui/datachecks.fpas)
