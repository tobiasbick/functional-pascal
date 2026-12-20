# Badge

Show a short status with a caption and a native size.

![Draft appears below the summary card.](../images/controls.png)

## Example

[View context](../README.md#example-context) · [Host support](../../inventory.md)

```pascal fragment=gui-view
  const Sample: View := View.Badge('Draft', Nav.Size.Medium);
```

## Interaction

Update the caption when the status changes. The badge has no activation message. Give any related command its own button.

## Focus and limits

Badges have no focus target. Use Small, Medium or Large. Keep the caption short enough for the surrounding row.

[Desktop views](../views.md) · [Renderer tests](../../../../../../tests/native/gui/renderer.fpas)
