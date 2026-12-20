# Button

Use a button for one command. Give each command a stable ID and a visible caption.

![Review opens the workspace dialog. Publish is disabled.](../images/controls.png)

## Example

[View context](../README.md#example-context) · [Host support](../../inventory.md)

```pascal fragment=gui-view
  const Sample: View := View.Button('review', 'Review', 'open-review', true);
```

## Interaction

Click Review or activate the focused button to send `open-review`. Set the dialog flag in the update. The caption can change without changing the ID.

## Focus and limits

Only enabled buttons accept a focus request. Set the last argument to `false` to suppress activation. CUI hides caption text from the first `##`.

[Desktop views](../views.md) · [Renderer tests](../../../../../../tests/native/gui/renderer.fpas)
