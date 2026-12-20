# Scroll

Give a single child a vertical viewport. Supply a local ID and the child.

![The editor and settings panes each have their own scroll region.](../images/controls.png)

## Example

[View context](../README.md#example-context) · [Host support](../../inventory.md)

```pascal fragment=gui-view
  const Sample: View := View.Scroll(
    'editor',
    View.Column([View.Text('Owner'), View.Text('Notes')])
  );
```

## Interaction

Reduce the window height and scroll the editor with the wheel. The host tracks the position. A scroll command can address the region by ID.

## Focus and limits

The viewport ID identifies the scroll region. Focus controls inside it by their own IDs. This shorthand fills the width. Use ScrollArea for more options.

[Desktop views](../views.md) · [Renderer tests](../../../../../../tests/native/gui/renderer.fpas)
