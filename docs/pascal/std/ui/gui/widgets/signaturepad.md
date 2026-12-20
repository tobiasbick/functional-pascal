# SignaturePad

Draw freehand strokes.

![Capture with SignaturePad](../images/capture.png)

## Example

[View context](../README.md#example-context) · [Capture](../capture.md)

```pascal fragment=gui-view
  const Sample: View := View.SignaturePad(
    'signature', Cap.Pad(Height := 180.0), function(E: Cap.Ink): string begin
      return 'changed';
    end function
  );
```

## Interaction and focus

Drag the pointer to draw. Release it to end a stroke. Select Clear to erase all strokes.
Placeholder supplies the empty hint. Ink sets the color. A zero height selects 180 points.

[Source](../../../../../../src/fpas/std/ui/gui/capture/widgets.fpas)
