# SignaturePad

Draw freehand strokes.

![Capture with SignaturePad](../images/capture.png)

## Example

[View context](../README.md#example-context) · [Capture](../capture.md)

```pascal fragment=gui-view
  const Sample: View := View.SignaturePad(
    'signature', Cap.Pad(Height := 180.0), function(E: Cap.Ink): string;
    begin
      return 'changed';
    end function
  );
```

## Interaction and focus

Drag the pointer to draw. Release it to end a stroke. Select Clear to erase all strokes.
Placeholder supplies the empty hint. Ink sets the color. A zero height selects 180 points.

On the web, press Tab to focus the pen. An MVU focus request can also use the scoped pad ID.
Move the cursor with the arrow keys. Each step covers one percent of the drawing range. Hold Shift for ten percent.
Press Space or Enter to start a stroke. Move the cursor to add points.
Press the same key again, press Escape or move focus away to lift the pen.
Lifting the pen keeps the points. The keyboard and pointer update the same [ink snapshot](../capture.md).

[Source](../../../../../../src/fpas/std/ui/gui/capture/widgets.fpas)
