# CardSurface

Use CardOptions for spacing, selection and hover behavior. Pass children and an optional click message.

![The preference controls share a rounded surface.](../images/controls.png)

## Example

[View context](../README.md#example-context) · [Host support](../../inventory.md)

```pascal fragment=gui-view
  const Sample: View := View.CardSurface(
    Layout.CardOptions(Id := Some('team'), Hoverable := true, Padding := 12.0),
    [View.Text('Design')],
    Some('open-team')
  );
```

## Interaction

Click a hoverable card to send the supplied message. Pass None for a passive container such as the preference group.

## Focus and limits

Use a stable ID on a hoverable card for programmatic focus. The Selected flag only controls appearance. Store selection in the model.

[Desktop views](../views.md) · [Renderer tests](../../../../../../tests/native/gui/renderer.fpas)
