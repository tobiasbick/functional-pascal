# HoldButton

Require a sustained press. Pass the local ID, caption, hold style and completion message.

![Hold to delete beside the install command.](../images/buttons.png)

## Example

[View context](../README.md#example-context) · [Host support](../../inventory.md)

```pascal fragment=gui-view
  const Sample: View := View.HoldButton(
    'remove', 'Hold to delete', Nav.HoldStyle(Icon := Icons.Trash), 'delete'
  );
```

## Interaction and focus

Hold the primary pointer button over the control. With keyboard focus, hold Space or Enter.
Release early to let the progress indicator return to zero. A completed hold sends `delete` once.
Release before the next hold.

Duration uses seconds. Zero selects 1.2 seconds. The default variant is Danger.
Icon supplies an optional leading glyph. Feedback can show a native notice on completion.
Keep the ID stable while the user holds the control.

[Views](../../../../../../src/fpas/std/ui/gui/views.fpas) · [Message tests](../../../../../../tests/fpas/std/ui/mvu/guiviews.fpas)
