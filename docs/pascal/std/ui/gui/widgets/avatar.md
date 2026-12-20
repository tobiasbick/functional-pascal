# Avatar

Display initials and presence.

![Feedback page with Avatar](../images/feedback.png)

## Example

[View context](../README.md#example-context) · [Feedback options](../feedback.md)

```pascal fragment=gui-view
  const Sample: View := View.Avatar(
    'Sam Whitfield',
    F.AvatarStyle(Points := 40.0, Status := 'online')
  );
```

## Interaction and focus

CUI derives initials from the name. The default shape is round. Set `Square` for a square avatar.
Use `online` or `busy` for the presence mark. An empty status omits it.
This display has no keyboard focus and sends no message.

[Source](../../../../../../src/fpas/std/ui/gui/feedback/widgets.fpas)
