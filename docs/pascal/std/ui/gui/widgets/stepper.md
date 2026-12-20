# Stepper

Show progress through an ordered list. Supply the labels and the current zero-based step.

![Navigation page with Stepper](../images/navigation-page.png)

## Example

[View context](../README.md#example-context) · [Host support](../../inventory.md)

```pascal fragment=gui-view
  const Sample: View := View.Stepper(['Account', 'Workspace', 'Invite team', 'Done'], 1);
```

## Interaction and focus

Supply at least one label and a valid index. CUI hides labels when the row is too narrow.
The row is read-only. It has no keyboard focus or activation message.
Use separate buttons to change the step. Keep the same button ID when Next changes to Finish.

[Source](../../../../../../src/fpas/std/ui/gui/navigation/paths.fpas) ·
[Native tests](../../../../../../tests/native/gui/inputchecks.fpas)
