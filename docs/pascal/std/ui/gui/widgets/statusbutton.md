# StatusButton

Show the result of a command.

![Actions with StatusButton](../images/actions.png)

## Example

[View context](../README.md#example-context) · [Actions](../actions.md)

```pascal fragment=gui-view
  const Sample: View := View.StatusButton(
    'save',
    'Save changes',
    Icons.Save,
    F.Status.Idle,
    'Saved',
    'start'
  );
```

## Interaction and focus

Supply the ID, caption, icon, status, success caption and start message.
Click or press Enter while idle to start work. Set the status in the model.
Busy, success and failure suppress activation. An empty success caption uses the CUI default.
The model controls how long each status remains visible.

[Source](../../../../../../src/fpas/std/ui/gui/actions/widgets.fpas) ·
[Native tests](../../../../../../tests/native/gui/actionchecks.fpas)
