# ListItem

Show a title, optional subtitle and avatar in an interactive row.

![Recent activity in the notification sheet](../images/notifications.png)

## Example

[View context](../README.md#example-context) · [Host support](../../inventory.md)

```pascal fragment=gui-view
  const Sample: View := View.ListItem(
    'activity', 'Jonas commented on Release 1.0', '2 minutes ago', 'Jonas Berg', 'open'
  );
```

## Interaction and focus

Use a stable local ID for focus. Click the row or focus it with Tab and press Enter.
This example sends `open`. The subtitle increases the row height.
An empty subtitle selects a single line. An empty avatar name omits the initials.
The application decides whether to open a document.

[Views](../../../../../../src/fpas/std/ui/gui/views.fpas) · [Native adapter](../../../../../../src/fpas/std/ui/gui/buttons/widgets.fpas) ·
[Tests](../../behavior.md#desktop-tests)
