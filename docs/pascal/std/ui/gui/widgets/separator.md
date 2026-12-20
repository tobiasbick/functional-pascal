# Separator

Draw a one-point rule across a stack. Separator takes no arguments.

![A rule separates the heading from the responsive grid.](../images/layout.png)

## Example

[View context](../README.md#example-context) · [Host support](../../inventory.md)

```pascal fragment=gui-view
  const Sample: View := View.Column(
    [View.Heading('Responsive grid', 2), View.Separator, View.Text('Navigation')]
  );
```

## Interaction

Use a column for a horizontal rule and a row for a vertical rule. The rule only draws and sends no message.

## Focus and limits

The separator has no focus target or drag behavior. Use Split when users need to move the divider.

[Desktop views](../views.md) · [Renderer tests](../../../../../../tests/native/gui/renderer.fpas)
