# Heading

Identify a section with a string and a level from 1 through 4.

![Workspace and Preferences mark the two panes.](../images/controls.png)

## Example

[View context](../README.md#example-context) · [Host support](../../inventory.md)

```pascal fragment=gui-view
  const Sample: View := View.Heading('Workspace', 2);
```

## Interaction

Change the title when the selected page changes. A heading has no keyboard action or message.

## Focus and limits

The renderer rejects other levels. The heading has no focus ID. Place navigation controls beside it when the section needs an action.

[Desktop views](../views.md) · [Renderer tests](../../../../../../tests/native/gui/renderer.fpas)
