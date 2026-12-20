# CopyButton

Copy a string through the platform clipboard. Pass the local ID, text and activation message.

![The copy button follows the install command.](../images/buttons.png)

## Example

[View context](../README.md#example-context) · [Host support](../../inventory.md)

```pascal fragment=gui-view
  const Sample: View := View.CopyButton('install', 'npm i cui', 'copy-requested');
```

## Interaction and focus

Click the icon or use Tab and Enter or Space. CUI displays a check mark temporarily.
The example sends `copy-requested`. The message reports activation. It does not verify the clipboard contents.
Keep the ID stable so CUI can retain the feedback across frames. Clipboard access depends on the platform.

[Views](../../../../../../src/fpas/std/ui/gui/views.fpas) · [Message tests](../../../../../../tests/fpas/std/ui/mvu/guiviews.fpas)
