# Spacer

Reserve a flexible share of unused main-axis space. Spacer has no parameters.

![The header keeps the version badge on the trailing edge.](../images/navigation.png)

## Example

[View context](../README.md#example-context) · [Host support](../../inventory.md)

```pascal fragment=gui-view
  const Sample: View := View.Row(
    [View.Text('CUI'), View.Spacer, View.Badge('Draft', Nav.Size.Small)]
  );
```

## Interaction

Change the available row width to move the trailing badge. The spacer takes unused space and sends no message.

## Focus and limits

There is no focus stop. In a fit-sized row there may be no spare width. Use Gap for a fixed distance.

[Desktop views](../views.md) · [Renderer tests](../../../../../../tests/native/gui/renderer.fpas)
