# StyledBadge

Label a state with a semantic color.

![Feedback page with StyledBadge](../images/feedback.png)

## Example

[View context](../README.md#example-context) · [Feedback options](../feedback.md)

```pascal fragment=gui-view
  const Sample: View := View.StyledBadge(
    'Active',
    F.BadgeStyle(Tone := F.Tone.Success, Dot := true)
  );
```

## Interaction and focus

Set `Size` to `Nav.Size.Small`, `Nav.Size.Medium` or `Nav.Size.Large`.
The default badge is neutral and medium. Set `Dot` to add a marker or `Solid` to fill the badge.
Keep the state in the caption so the reader can identify it without color.
This display has no keyboard focus and sends no message.

[Source](../../../../../../src/fpas/std/ui/gui/feedback/widgets.fpas)
