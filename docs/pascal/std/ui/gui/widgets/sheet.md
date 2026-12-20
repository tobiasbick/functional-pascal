# Sheet

Open a temporary panel at a window edge. Supply an ID, title, style, open flag, body and dismissal message.

![The navigation sheet opens from the left over the compact layout.](../images/drawer.png)

## Example

[View context](../README.md#example-context) · [Host support](../../inventory.md)

```pascal fragment=gui-view
  const Sample: View := View.Sheet(
    'menu',
    'CUI',
    Nav.SheetStyle(Side := Nav.Edge.Left, Points := 280.0),
    true,
    View.Text('Components'),
    'close-menu'
  );
```

## Interaction

Open the compact menu and dismiss it with Escape or the close control. Handle `close-menu` by clearing the flag. Close the sheet after a destination change too.

## Focus and limits

Keep the sheet mounted during closing for focus restoration. The default edge is right. Zero points selects the native size. Use Description for a subtitle.

[Desktop views](../views.md) · [Renderer tests](../../../../../../tests/native/gui/renderer.fpas)
