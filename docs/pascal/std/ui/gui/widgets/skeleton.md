# Skeleton

Reserve space while content loads.

![Feedback page with Skeleton](../images/feedback.png)

## Example

[View context](../README.md#example-context) · [Feedback options](../feedback.md)

```pascal fragment=gui-view
  const Sample: View := View.Skeleton(Layout.Extent.Fill, 12.0);
```

## Interaction and focus

Use a fixed width, a percentage or the available width. Dimensions must be nonnegative.
Replace the placeholder with the content when it arrives.
This display has no keyboard focus and sends no message.

[Source](../../../../../../src/fpas/std/ui/gui/feedback/widgets.fpas)
