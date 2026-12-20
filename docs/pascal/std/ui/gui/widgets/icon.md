# Icon

Draw a glyph from the CUI icon font.

![Overlay controls and their anchors](../images/overlays.png)

## Example

[View context](../README.md#example-context) · [Host support](../../inventory.md)

```pascal fragment=gui-view
  const Sample: View := View.Icon(
    Icons.Ellipsis, 18.0, Layout.Color.Theme(Layout.ColorRole.TextMuted)
  );
```

## Interaction and focus

Pass a nonempty glyph, a nonnegative size in points and a color.
Zero selects 16 points. Layout.Color.Default selects the foreground.
The icon has no keyboard focus, pointer action or message. Use [IconButton](iconbutton.md) for an action.

[Views](../../../../../../src/fpas/std/ui/gui/views.fpas) · [Native adapter](../../../../../../src/fpas/std/ui/gui/buttons/widgets.fpas) ·
[Tests](../../behavior.md#desktop-tests)
