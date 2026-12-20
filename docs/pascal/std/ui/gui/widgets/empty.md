# Empty

Represent an absent child when both branches require a view. Empty has no parameters or visible output.

![The compact layout omits the docked sidebar.](../images/compact.png)

## Example

[View context](../README.md#example-context) · [Host support](../../inventory.md)

```pascal fragment=gui-view
  const Sample: View := View.Empty;
```

## Interaction

Replace the placeholder with a real node when the model changes. Empty emits no input. The compact scene illustrates omitted content.

## Focus and limits

There is no focus target. Removing an editor releases its host buffer. Keep its text in the model if the editor can return.

[Desktop views](../views.md) · [Renderer tests](../../../../../../tests/native/gui/renderer.fpas)
