# Column

Stack child views from top to bottom. Pass an ordered array.

![The review body stacks the owner, notes and Done.](../images/dialog.png)

## Example

[View context](../README.md#example-context) · [Host support](../../inventory.md)

```pascal fragment=gui-view
  const Sample: View := View.Column([View.Text('Owner'), View.Text('Maya Okafor')]);
```

## Interaction

Rebuild the array to insert or remove a row. Child controls keep their own messages. The column has no selection behavior.

## Focus and limits

Focus belongs to the children. Use Container when you need explicit padding, alignment or dimensions.

[Desktop views](../views.md) · [Renderer tests](../../../../../../tests/native/gui/renderer.fpas)
