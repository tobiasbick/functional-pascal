# Alert

Display a notice with an optional dismiss button.

![Feedback page with Alert](../images/feedback.png)

## Example

[View context](../README.md#example-context) · [Feedback options](../feedback.md)

```pascal fragment=gui-view
  const Sample: View := View.Alert(
    'storage',
    'Storage almost full',
    F.AlertStyle(Tone := F.Tone.Warning),
    Some('dismiss')
  );
```

## Interaction and focus

Set `Description` to add detail. The default tone is neutral. Pass `None` for a persistent notice.
With `Some`, CUI adds a focusable close button. Remove the alert from the model when it sends the message.
CUI remembers the dismissal for that ID.

[Source](../../../../../../src/fpas/std/ui/gui/feedback/widgets.fpas) ·
[Native tests](../../../../../../tests/native/gui/feedbackchecks.fpas)
