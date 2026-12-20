# Row

Place an array of children side by side. Insert a Gap for fixed space.

![Review and Publish share a row.](../images/controls.png)

## Example

[View context](../README.md#example-context) · [Host support](../../inventory.md)

```pascal fragment=gui-view
  const Sample: View := View.Row(
    [
      View.Button('review', 'Review', 'review', true),
      View.Gap(8.0),
      View.Button('publish', 'Publish', 'publish', false)
    ]
  );
```

## Interaction

Activate an enabled child to send its message. The row does not translate messages. Preserve control IDs when the order changes.

## Focus and limits

Only interactive children accept focus. Use Container with wrapping or Responsive when the row can exceed the available width.

[Desktop views](../views.md) · [Renderer tests](../../../../../../tests/native/gui/renderer.fpas)
