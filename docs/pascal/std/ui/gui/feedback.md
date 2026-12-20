# Desktop feedback

Import `Std.Ui.Gui.Feedback` as `F`. Use the [view constructors](README.md#find-a-view)
to display model state. CUI draws the indicators and controls their animation.

## Messages

- [Alert](widgets/alert.md) sends a dismissal message if you supply one. Remove the alert on dismissal.
- [EmptyState](widgets/emptystate.md) sends the action message. Set `Feedback` to show a toast on activation.
- [StatusSpinner](widgets/statusspinner.md) displays the job state. Use a separate button to start the job.
  Disable the button while the job runs. Subscribe to a two-second timer only while the model is busy.

## Display

Use [Progress](widgets/progress.md) or [ProgressRing](widgets/progressring.md) for a fraction.
Use [Meter](widgets/meter.md) for a quantity and a limit.
Use [Spinner](widgets/spinner.md) when you have no estimate.
[Skeleton](widgets/skeleton.md) reserves space. [SkeletonGroup](widgets/skeletongroup.md) shares a sweep.

Use [TimelineItem](widgets/timelineitem.md) for each event and [StyledBadge](widgets/styledbadge.md)
for short labels. [Avatar](widgets/avatar.md) shows initials and optional presence.
[AvatarGroup](widgets/avatargroup.md) limits the number of visible names.

## Implementation and tests

[Public options](../../../../../src/fpas/std/ui/gui/feedback.fpas) ·
[CUI imports](../../../../../src/fpas/std/ui/gui/feedback/native.fpas) ·
[Renderer](../../../../../src/fpas/std/ui/gui/feedback/widgets.fpas) ·
[Pointer and keyboard tests](../../../../../tests/native/gui/feedbackchecks.fpas) ·
[Behavior matrix](../behavior.md)
