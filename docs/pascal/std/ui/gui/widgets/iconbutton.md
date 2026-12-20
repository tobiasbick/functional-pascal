# IconButton

Offer an action in a small area. Supply a stable ID, an icon glyph, a tooltip and an activation message.

![The menu glyph opens the compact sidebar.](../images/compact.png)

## Example

[View context](../README.md#example-context) · [Host support](../../inventory.md)

```pascal fragment=gui-view
  const Sample: View := View.IconButton('components', Icons.Menu, 'Components', 'open-menu');
```

## Interaction

Hover to read the tooltip. Click or activate the focused control to send `open-menu`.

## Focus and limits

Focus targets the button ID. Use a glyph from Std.Ui.Gui.Icons. For an action that needs a persistent label, use Button.

[Desktop views](../views.md) · [Renderer tests](../../../../../../tests/native/gui/renderer.fpas)
