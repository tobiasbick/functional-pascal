# StyledDialog

Set a native description and width for a modal. Pass the ID, title, style, open flag, child and dismissal message.

![A 400-point confirmation with the description below its title.](../images/buttons-confirm.png)

## Example

[View context](../README.md#example-context) · [Host support](../../inventory.md)

```pascal fragment=gui-view
  const Sample: View := View.StyledDialog(
    'confirm', 'Delete this project?',
    Nav.DialogStyle(Description := 'You cannot undo this.', Width := 400.0),
    true, View.Button('cancel', 'Cancel', 'cancel', true), 'dismiss'
  );
```

## Interaction and focus

Width defaults to zero, which selects the CUI default of 440 points. Description defaults to empty.
Draggable and Resizable default to false. Enable them to move the header or resize the dialog.

Escape, the close control and an outside click can send `dismiss`. The button sends `cancel`.
Clear the open flag in both cases. Keep the dialog in the tree to let CUI restore focus.
The ID scopes child controls. Use `confirm/cancel` to target the button.

[Views](../../../../../../src/fpas/std/ui/gui/views.fpas) · [Message tests](../../../../../../tests/fpas/std/ui/mvu/guiviews.fpas)
