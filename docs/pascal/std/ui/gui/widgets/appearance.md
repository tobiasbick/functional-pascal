# Appearance

Set the window theme and accent before rendering the child. Use one wrapper around the complete shell.

![The sidebar and content share the light theme.](../images/navigation.png)

## Example

[View context](../README.md#example-context) · [Host support](../../inventory.md)

```pascal fragment=gui-view
  const Sample: View := View.Appearance(Nav.Theme.Light, Nav.Accent.Blue, View.Text('Workspace'));
```

## Interaction

Handle a theme or accent choice in the model. Rebuild the wrapper with the new values. The wrapper emits no input messages.

## Focus and limits

Focus stays with the child controls. Appearance changes window state. Do not rely on nested wrappers to isolate the colors of siblings.

[Desktop views](../views.md) · [Renderer tests](../../../../../../tests/native/gui/renderer.fpas)
