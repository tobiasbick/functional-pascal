# Dialog

Ask for a decision above the current view. Pass the ID, title, open flag, body and dismissal message.

![Review workspace shows the owner and notes above Done.](../images/dialog.png)

## Example

[View context](../README.md#example-context) · [Host support](../../inventory.md)

```pascal fragment=gui-view
  const Sample: View := View.Dialog(
    'review',
    'Review workspace',
    true,
    View.Button('done', 'Done', 'accept', true),
    'cancel'
  );
```

## Interaction

Handle `accept` separately from `cancel`. Escape, the close control or an outside click can dismiss the dialog. Clear the open flag in both paths.

## Focus and limits

The dialog ID scopes child controls. Keep the node in the tree while it closes so CUI can restore focus. Set the flag from the model.

[Desktop views](../views.md) · [Renderer tests](../../../../../../tests/native/gui/renderer.fpas)
