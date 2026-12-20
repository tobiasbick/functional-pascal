# PasswordStrength

Display the CUI meter for the same string as a masked field.

![The meter below New password starts empty.](../images/inputs.png)

## Example

[View context](../README.md#example-context) · [Host support](../../inventory.md)

```pascal fragment=gui-view
  const Sample: View := View.PasswordStrength('');
```

## Interaction and focus

This display has no focus target, pointer action or message. It updates when its input changes.
Pass the current model value on each redraw. Two password fields can share that value.
The native score controls the display. The application owns its validation rules.

[Input options](../inputs.md) · [Views](../../../../../../src/fpas/std/ui/gui/views.fpas) · [Message tests](../../../../../../tests/fpas/std/ui/mvu/guiviews.fpas)
