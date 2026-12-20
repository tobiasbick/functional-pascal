# Text

Draw plain text in the active theme. Supply the content as a single string.

![Full name labels the editor above the search field.](../images/controls.png)

## Example

[View context](../README.md#example-context) · [Host support](../../inventory.md)

```pascal fragment=gui-view
  const Sample: View := View.Text('Full name');
```

## Interaction

The node draws the supplied value on each render. It has no activation message. Place it next to the control it describes.

## Focus and limits

Label text has no focus ID. Use a NUL-free string. Choose StyledText when the native body font or wrapping policy does not fit.

[Desktop views](../views.md) · [Renderer tests](../../../../../../tests/native/gui/renderer.fpas)
