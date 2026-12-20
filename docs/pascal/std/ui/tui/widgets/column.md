# Column

Stack children from top to bottom. Pass the child array and Flow options.

![The sidebar lists destinations in a column.](../images/layout.png)

## Example

[View context](../README.md#example-context) · [Host support](../../inventory.md)

```pascal fragment=tui-view
  const Sample: View := View.Column(
    [
      View.Text('Components', Tui.Style(Bold := true)),
      View.Link('home', 'Overview', 'open', Tui.Style())
    ],
    Views.Flow()
  );
```

## Interaction

Tab reaches the link and skips the heading. The column sends no message. Use a key handler to map arrow keys.

## Focus and limits

The column has no focus ID or automatic scrolling. At short heights keep the selected link in the visible slice. Align controls horizontal placement.

[Terminal layout](../layout.md) · [Frame tests](../../../../../../tests/fpas/std/ui/tui/frames.fpas)
