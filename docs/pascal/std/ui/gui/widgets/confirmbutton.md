# ConfirmButton

Confirm a destructive action.

![Actions with ConfirmButton](../images/actions.png)

## Example

[View context](../README.md#example-context) · [Actions](../actions.md)

```pascal fragment=gui-view
  const Sample: View := View.ConfirmButton('remove', 'Delete project', Icons.Trash, 'confirmed');
```

## Interaction and focus

Supply a stable ID, caption, optional icon and message.
Click or press Enter once to arm the button. Activate it again within three seconds to send the message.
Press Escape while focused or hovered to cancel. CUI also cancels when the timeout expires.

[Source](../../../../../../src/fpas/std/ui/gui/actions/widgets.fpas) ·
[Native tests](../../../../../../tests/native/gui/actionchecks.fpas)
