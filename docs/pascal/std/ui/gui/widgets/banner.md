# Banner

Show an announcement.

![Disclosure with Banner](../images/disclosure.png)

## Example

[View context](../README.md#example-context) · [Disclosure](../disclosure.md)

```pascal fragment=gui-view
  const Sample: View := View.Banner(
    'New release',
    true,
    X.Banner(Action := 'Read', Dismissible := true),
    'dismiss',
    'read',
    Nav.Notice(Title := 'Opening notes')
  );
```

## Interaction and focus

Text identifies the announcement. Open controls visibility. Set Dismissible to show a close button.
Click it to send Dismiss. Set Action to show a button that sends Activate and displays Note.
The default tone is neutral. Icon replaces the default glyph. Use Tab to reach the buttons.

[Source](../../../../../../src/fpas/std/ui/gui/disclosure/widgets.fpas)
