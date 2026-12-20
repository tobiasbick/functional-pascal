# Box

Allocate cells around one child. Use BoxOptions for dimensions, insets, growth and fill.

![The example reserves a fixed width for the navigation pane.](../images/layout.png)

## Example

[View context](../README.md#example-context) · [Host support](../../inventory.md)

```pascal fragment=tui-view
  const Sample: View := View.Box(
    View.Text('Overview', Tui.Style()),
    Views.BoxOptions(Columns := Some(19), Padding := Views.Insets(Left := 1))
  );
```

## Interaction

The child keeps its input behavior. Padding only changes layout. Draw visible border glyphs separately.

## Focus and limits

A box has no focus ID. Dimensions include padding. Use Grow to share spare cells. A fill supplies missing child colors.

[Terminal layout](../layout.md) · [Frame tests](../../../../../../tests/fpas/std/ui/tui/frames.fpas)
