# Group

Submit an array of siblings without adding a container. Use it for an application body and its overlays.

![The navigation sheet overlays the compact shell.](../images/drawer.png)

## Example

[View context](../README.md#example-context) · [Host support](../../inventory.md)

```pascal fragment=gui-view
  const Sample: View := View.Group(
    [View.Text('Workspace'), View.Dialog('review', 'Review', false, View.Text('Ready'), 'close')]
  );
```

## Interaction

Children keep their own input and messages. Supply a closed dialog alongside the body and change its open flag to show it.

## Focus and limits

Group adds no focus target or ID scope. Use Scope for repeated local IDs. Use Row or Column for explicit placement.

[Desktop views](../views.md) · [Renderer tests](../../../../../../tests/native/gui/renderer.fpas)
