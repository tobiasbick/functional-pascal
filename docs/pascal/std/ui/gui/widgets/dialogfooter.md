# DialogFooter

Place an array of actions at the right edge of a dialog.

![Cancel and Delete project in the confirmation footer.](../images/buttons-confirm.png)

## Example

[View context](../README.md#example-context) · [Host support](../../inventory.md)

```pascal fragment=gui-view
  const Sample: View := View.Dialog(
    'confirm', 'Delete this project?', true,
    View.DialogFooter(
      [
        View.Button('cancel', 'Cancel', 'cancel', true),
        View.Button('delete', 'Delete project', 'delete', true)
      ]
    ), 'cancel'
  );
```

## Interaction and focus

Use the footer inside a dialog. Each button retains its activation message and focus target.
Click a button or use Tab and Enter to choose an action. The footer has no ID or message of its own.
Handle `delete` and `cancel` in the update function. Close the dialog by clearing its open flag.

[Views](../../../../../../src/fpas/std/ui/gui/views.fpas) · [Message tests](../../../../../../tests/fpas/std/ui/mvu/guiviews.fpas)
