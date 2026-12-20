# StatusSpinner

Show the state of a job.

![Feedback page with StatusSpinner](../images/feedback.png)

## Example

[View context](../README.md#example-context) · [Feedback options](../feedback.md)

```pascal fragment=gui-view
  const Sample: View := View.StatusSpinner('upload', F.Status.Busy, 18.0);
```

## Interaction and focus

Use a stable ID for the job. Set the status to `Idle`, `Busy`, `Success` or `Failed`.
Zero points selects the CUI size. CUI controls the transition. The model controls the job.
This display has no keyboard focus and sends no message.

[Source](../../../../../../src/fpas/std/ui/gui/feedback/widgets.fpas) ·
[Native tests](../../../../../../tests/native/gui/feedbackchecks.fpas)
