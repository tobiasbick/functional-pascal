# Box

Group one child in a default layout box. The illustration uses configured containers for visible tile borders.

![The grid illustrates boxes with explicit borders and padding.](../images/layout.png)

## Example

[View context](../README.md#example-context) · [Host support](../../inventory.md)

```pascal fragment=gui-view
  const Sample: View := View.Box(View.Text('Inspector'));
```

## Interaction

The box only participates in layout. Child input travels to the update unchanged. Replace the child to change the contents.

## Focus and limits

There is no focus target on the box. It uses default BoxOptions. Choose Container to set a border, padding or an ID.

[Desktop views](../views.md) · [Renderer tests](../../../../../../tests/native/gui/renderer.fpas)
