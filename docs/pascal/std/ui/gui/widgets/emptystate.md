# EmptyState

Offer an action when a collection is empty.

![Feedback page with EmptyState](../images/feedback.png)

## Example

[View context](../README.md#example-context) · [Feedback options](../feedback.md)

```pascal fragment=gui-view
  const Sample: View := View.EmptyState(
    'projects',
    'No projects yet',
    F.EmptyStyle(Action := 'New project'),
    'create'
  );
```

## Interaction and focus

Supply a nonempty action caption. The icon and description are optional.
Click the action or press Enter with the button in focus. The host sends the message and can show a notice.
The application decides whether to add an item.

[Source](../../../../../../src/fpas/std/ui/gui/feedback/widgets.fpas) ·
[Native tests](../../../../../../tests/native/gui/feedbackchecks.fpas)
