# Text

Display one or more lines of text with a terminal style. LF starts a new row.

![Text describes the selected build step.](../images/layout.png)

## Example

[View context](../README.md#example-context) · [Host support](../../inventory.md)

```pascal fragment=tui-view
  const Sample: View := View.Text('Create a workspace', Tui.Style(Bold := true));
```

## Interaction

Text has no input message. Replace the string in the next view to update the screen. Use Tui.Width for display width.

## Focus and limits

The text has no focus ID. Clipping preserves complete graphemes. A wide glyph needs two available cells.

[Terminal layout](../layout.md) · [Frame tests](../../../../../../tests/fpas/std/ui/tui/frames.fpas)
