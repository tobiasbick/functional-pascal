# Progress

Show how much work is complete.

![Feedback page with Progress](../images/feedback.png)

## Example

[View context](../README.md#example-context) · [Feedback options](../feedback.md)

```pascal fragment=gui-view
  const Sample: View := View.Progress(
    0.68,
    F.ProgressStyle(Label := 'Uploading assets', ShowValue := true)
  );
```

## Interaction and focus

Set Width and Height in points. Zero uses the native default for each dimension.
Pass a fraction from zero to one. The default track has no label or value.
Use `ShowValue` for a percentage or `Indeterminate` for a moving track with no percentage.
Set `Dither` for the dot pattern.
This display has no keyboard focus and sends no message.

[Source](../../../../../../src/fpas/std/ui/gui/feedback/widgets.fpas)
