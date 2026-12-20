# Meter

Compare usage with a limit.

![Feedback page with Meter](../images/feedback.png)

## Example

[View context](../README.md#example-context) · [Feedback options](../feedback.md)

```pascal fragment=gui-view
  const Sample: View := View.Meter('Storage', 18.4, 20.0, 'GB');
```

## Interaction and focus

Use a positive total and a value between zero and the total. Supply the units as text.
CUI chooses the fill color from the fraction in use.
CUI displays only the caption before the first `##`. Keep that delimiter out of visible labels.
This display has no keyboard focus and sends no message.

[Source](../../../../../../src/fpas/std/ui/gui/feedback/widgets.fpas)
