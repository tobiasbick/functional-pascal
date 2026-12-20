# AccentSwatch

Choose an accent by color. Pass the ID, palette value, selection flag and activation message.

![Eight color swatches appear below the theme selector.](../images/navigation.png)

## Example

[View context](../README.md#example-context) · [Host support](../../inventory.md)

```pascal fragment=gui-view
  const Sample: View := View.AccentSwatch('blue', Nav.Accent.Blue, false, 'use-blue');
```

## Interaction

Hover for the native color name. Click the swatch to send `use-blue`. Update both the selection flag and the accent supplied to Appearance.

## Focus and limits

The adapter draws a 22-point canvas and handles clicks. It does not apply a programmatic focus request. Offer another keyboard route such as a palette command.

[Desktop views](../views.md) · [Renderer tests](../../../../../../tests/native/gui/renderer.fpas)
