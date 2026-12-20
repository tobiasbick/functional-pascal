# ButtonGroup

Join adjacent buttons with a shared outline. Pass an array of children.

![Bold, Italic and Underline share one outline.](../images/buttons.png)

## Example

[View context](../README.md#example-context) · [Host support](../../inventory.md)

```pascal fragment=gui-view
  const Sample: View := View.ButtonGroup(
    [
      View.Button('bold', 'Bold', 'bold', true),
      View.Button('italic', 'Italic', 'italic', true)
    ]
  );
```

## Interaction and focus

Each child keeps its own ID, focus and activation message. Click a child or use Tab and Enter.
The group has no focus target, selection state or message. Use distinct child IDs.
Use Segmented when exactly one option must stay selected.

[Views](../../../../../../src/fpas/std/ui/gui/views.fpas) · [Message tests](../../../../../../tests/fpas/std/ui/mvu/guiviews.fpas)
