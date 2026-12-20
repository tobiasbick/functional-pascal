# Button

Give a command a stable ID, caption, message and enabled flag. Enabled buttons have a tinted background or an underline when RGB colors are unavailable. A leading dot marks a disabled button.

![Buttons add and run jobs or open the queue menu.](../images/actions.png)

## Example

[View context](../README.md#example-context) · [Host support](../../inventory.md)

```pascal fragment=tui-view
  const Sample: View := View.Button('save', 'Save changes', 'save', true);
```

## Interaction

Tab or Shift+Tab moves focus. Enter, Space or a left click sends `save`. Disable the action in the model after saving.

## Focus and limits

Focus inverts the colors. Disabled and fully clipped buttons cannot activate. Visible IDs must be unique across buttons and links.

[Terminal layout](../layout.md) · [Frame tests](../../../../../../tests/fpas/std/ui/tui/frames.fpas)
