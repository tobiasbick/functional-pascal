# Link

Present one line of actionable text with a custom style. Supply an ID, caption, message and style.

![A focused label activates the name editor.](../images/inputs.png)

## Example

[View context](../README.md#example-context) · [Host support](../../inventory.md)

```pascal fragment=tui-view
  const Sample: View := View.Link(
    'name',
    ' Maya Okafor ',
    'edit-name',
    Tui.Style(Underlined := true)
  );
```

## Interaction

Tab to the link and press Enter or Space, or click it. The message starts application editing. Handle text and Backspace through RunWithInput.

## Focus and limits

Focus inverts the colors. A link has no disabled flag, caret or editor buffer. Use Text for a passive label. Keep IDs distinct from button IDs.

[Terminal layout](../layout.md) · [Frame tests](../../../../../../tests/fpas/std/ui/tui/frames.fpas)
