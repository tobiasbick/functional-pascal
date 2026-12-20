# StyledButton

Choose a variant, size, glyphs and state for an action. Pass a local ID, caption, style and activation message.

![Variants, sizes, icons and states of buttons.](../images/buttons.png)

## Example

[View context](../README.md#example-context) · [Host support](../../inventory.md)

```pascal fragment=gui-view
  const Sample: View := View.StyledButton(
    'create', 'New project',
    Nav.ButtonStyle(Variant := Nav.ButtonVariant.Primary, Icon := Icons.Plus),
    'create-project'
  );
```

## Interaction and focus

Click or focus the button with Tab and press Enter or Space. The example sends `create-project`.
Disabled and Loading block activation. Selected changes the appearance. Keep its value in the model.

The default style uses medium size. A standalone labeled button defaults to Secondary.
Icon buttons and grouped buttons default to Ghost.
Other variants are Primary, Outline, Danger and Link. Use Small or Large to change the height.
Use Icon and IconRight for leading and trailing glyphs. Set IconOnly to true to use the caption as the tooltip.
FullWidth requests the available width. Shortcut adds a hint to the tooltip. Register shortcuts separately.

Feedback can queue a native notice on activation. Its default title is empty, which suppresses the notice.
Description adds a second line. Danger takes priority over Success, then Info.
ShowTimer displays the remaining time. Action supplies a label only.
The view does not report a click on the toast action.

Use Popup to open, toggle or close a [Popover](popover.md). The default leaves popup state unchanged.
Use `Nav.PopupAction.Open` for a [confirmation](confirmpopover.md).

[Button adapter](../../../../../../src/fpas/std/ui/gui/buttons/widgets.fpas)

[Views](../../../../../../src/fpas/std/ui/gui/views.fpas) · [Message tests](../../../../../../tests/fpas/std/ui/mvu/guiviews.fpas)
