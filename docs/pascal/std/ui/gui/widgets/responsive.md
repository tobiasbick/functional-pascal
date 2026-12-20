# Responsive

Select a view by viewport width in logical points. Supply a threshold, narrow branch and wide branch.

![The compact branch replaces the persistent sidebar with a menu.](../images/compact.png)

## Example

[View context](../README.md#example-context) · [Host support](../../inventory.md)

```pascal fragment=gui-view
  const Sample: View := View.Responsive(760.0, View.Text('Menu'), View.Text('Components'));
```

## Interaction

Resize through the threshold. Widths below it draw the narrow branch. Equality selects the wide branch. Live resize can change the branch without a model update.

## Focus and limits

Only the visible branch supplies focus targets. Subscribe to viewport changes to reset model state, such as an open drawer.

[Desktop views](../views.md) · [Renderer tests](../../../../../../tests/native/gui/renderer.fpas)
