# StyledText

Set a font role, point size, color, line height or wrapping policy for one string.

![The CUI label uses a medium font beside the menu icon.](../images/compact.png)

## Example

[View context](../README.md#example-context) · [Host support](../../inventory.md)

```pascal fragment=gui-view
  const Sample: View := View.StyledText(
    'CUI',
    Nav.TextStyle(Typeface := Nav.Font.Medium, Points := 15.0)
  );
```

## Native presets

Set `Nav.TextStyle(Appearance := Nav.TextAppearance.Code)` for a short piece of inline code.
Use `Label`, `Secondary` or `Muted` for themed text. Use `Keycap` for a space-separated shortcut such as `Ctrl Shift P`.
Use `Emoji` for one emoji. CUI uses the system emoji font and defaults to 20 points.

The default `Custom` appearance uses the individual style fields. The presets use native styling.
Only `Emoji` also reads `Points`. Missing glyphs and small bitmap sizes can leave an empty space.

## Interaction

Change the content or style when the model changes. The node only draws text and sends no activation message.

## Focus and limits

Text has no focus target. Zero points and zero line height use the native defaults. Use NoWrap only when a single line can fit.

[Desktop views](../views.md) · [Renderer tests](../../../../../../tests/native/gui/renderer.fpas)
