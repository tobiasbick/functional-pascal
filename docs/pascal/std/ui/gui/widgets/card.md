# Card

Group one child under a title using the default native card style.

![The Owner card shows the committed name.](../images/controls.png)

## Example

[View context](../README.md#example-context) · [Host support](../../inventory.md)

```pascal fragment=gui-view
  const Sample: View := View.Card('Owner', View.Text('Maya Okafor'));
```

## Interaction

The card displays its title and child without a click message.

## Focus and limits

The title and card are passive. Focus targets belong to child controls. Use CardSurface for a clickable card.

[Desktop views](../views.md) · [Renderer tests](../../../../../../tests/native/gui/renderer.fpas)
