# Container

Configure layout with BoxOptions and an array of children. Use Grid with a column count and minimum column width for wrapping tiles.

![The three tiles fit one row at 720 points.](../images/layout.png)

## Example

[View context](../README.md#example-context) · [Host support](../../inventory.md)

```pascal fragment=gui-view
  const Sample: View := View.Container(
    Layout.BoxOptions(
      Flow := Layout.Flow.Grid,
      Width := Layout.Extent.Fill,
      Columns := 3,
      MinColumnWidth := 200.0,
      Gap := 16.0
    ),
    [View.Text('Navigation'), View.Text('Content'), View.Text('Inspector')]
  );
```

## Interaction

Resize the grid scene to move the last tile onto another row. Layout follows available space without an update message.

## Focus and limits

A layout ID can identify a reveal target. Interactive children handle focus. Width and height default to Fit. Dimensions use logical points.

[Desktop views](../views.md) · [Renderer tests](../../../../../../tests/native/gui/renderer.fpas)
