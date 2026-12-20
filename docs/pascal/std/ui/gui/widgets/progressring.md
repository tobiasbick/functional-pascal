# ProgressRing

Display a goal as a circular percentage.

![Feedback page with ProgressRing](../images/feedback.png)

## Example

[View context](../README.md#example-context) · [Feedback options](../feedback.md)

```pascal fragment=gui-view
  const Sample: View := View.ProgressRing('Onboarding', 0.72, 104.0);
```

## Interaction and focus

Pass a fraction from zero to one and a nonnegative diameter in points.
The caption identifies the goal.
CUI displays only the caption before the first `##`. Keep that delimiter out of visible labels.
This display has no keyboard focus and sends no message.

[Source](../../../../../../src/fpas/std/ui/gui/feedback/widgets.fpas)
