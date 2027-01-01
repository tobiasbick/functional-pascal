# ReorderList

Reorder items by dragging.

![Data display with ReorderList](../images/data.png)

## Example

[View context](../README.md#example-context) · [Data display](../data.md)

```pascal fragment=gui-view
  const Sample: View := View.ReorderList(
    'tasks',
    [0, 1],
    [View.Text('Write notes'), View.Text('Record demo')],
    function(Value: array of int32): string;
    begin
      return 'save';
    end function,
    Nav.Notice(Title := 'Order saved')
  );
```

## Interaction and focus

Pass a stable ID, an array of zero-based indices, the source views, a change handler and a notice.
Use each index exactly once. CUI accepts up to 256 items. Supply at least one.
Drag a row past the center of another row. Release it to send the new order. Store the order in the model.
An empty notice title suppresses the toast. The drag handle has no keyboard focus.

[Source](../../../../../../src/fpas/std/ui/gui/data/widgets.fpas) ·
[Native tests](../../../../../../tests/native/gui/datachecks.fpas)
