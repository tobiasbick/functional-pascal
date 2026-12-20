# ThemeToggle

Switch between light and dark.

![Actions with ThemeToggle](../images/actions.png)

## Example

[View context](../README.md#example-context) · [Actions](../actions.md)

```pascal fragment=gui-view
  const Sample: View := View.ThemeToggle('toggle', 'toggle');
```

## Interaction and focus

Use a stable ID. Click the sun or moon or focus the button and press Enter.
The control changes the CUI theme and sends the specified message.
Update the theme in the model so the next frame keeps the choice.

[Source](../../../../../../src/fpas/std/ui/gui/actions/widgets.fpas) ·
[Native tests](../../../../../../tests/native/gui/actionchecks.fpas)
