# Gap

Reserve a fixed number of logical points on the main axis.

![A short gap separates Review and Publish.](../images/controls.png)

## Example

[View context](../README.md#example-context) · [Host support](../../inventory.md)

```pascal fragment=gui-view
  const Sample: View := View.Row([View.Text('Review'), View.Gap(8.0), View.Text('Publish')]);
```

## Interaction

A row uses horizontal space and a column uses vertical space. Gap has no input handler. Use the container gap option for repeated spacing.

## Focus and limits

Focus passes between the surrounding controls. A fixed gap consumes space even when a row becomes narrow.

[Desktop views](../views.md) · [Renderer tests](../../../../../../tests/native/gui/renderer.fpas)
