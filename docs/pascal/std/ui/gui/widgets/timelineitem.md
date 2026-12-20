# TimelineItem

Show an event in an activity list.

![Feedback page with TimelineItem](../images/feedback.png)

## Example

[View context](../README.md#example-context) · [Feedback options](../feedback.md)

```pascal fragment=gui-view
  const Sample: View := View.TimelineItem(
    'Deployed to production',
    F.TimelineStyle(Time := '2m ago', Last := true)
  );
```

## Interaction and focus

The time, description and icon are optional. The default tone is neutral.
Set `Last` on the final item to stop the connector.
This display has no keyboard focus and sends no message.

[Source](../../../../../../src/fpas/std/ui/gui/feedback/widgets.fpas)
