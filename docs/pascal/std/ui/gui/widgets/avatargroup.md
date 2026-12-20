# AvatarGroup

Show a team in a row of avatars.

![Feedback page with AvatarGroup](../images/feedback.png)

## Example

[View context](../README.md#example-context) · [Feedback options](../feedback.md)

```pascal fragment=gui-view
  const Sample: View := View.AvatarGroup(['Kwame Asante', 'Hana Novak', 'Elif Kaya'], 2, 32.0);
```

## Interaction and focus

Supply at least one name and a positive limit. CUI counts the people beyond the limit.
The size in points applies to the whole set of initials.
This display has no keyboard focus and sends no message.

[Source](../../../../../../src/fpas/std/ui/gui/feedback/widgets.fpas)
