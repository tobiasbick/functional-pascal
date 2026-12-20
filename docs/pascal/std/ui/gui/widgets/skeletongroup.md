# SkeletonGroup

Synchronize loading placeholders.

![Feedback page with SkeletonGroup](../images/feedback.png)

## Example

[View context](../README.md#example-context) · [Feedback options](../feedback.md)

```pascal fragment=gui-view
  const Sample: View := View.SkeletonGroup(true, 10.0, View.Skeleton(Layout.Extent.Fill, 8.0));
```

## Interaction and focus

Set the first argument to `true` for dots. Pass a nonnegative gap in points.
Use a group as the child to align several placeholders in the same sweep.
The group itself has no keyboard focus. Child controls keep their own messages.

[Source](../../../../../../src/fpas/std/ui/gui/feedback/widgets.fpas)
