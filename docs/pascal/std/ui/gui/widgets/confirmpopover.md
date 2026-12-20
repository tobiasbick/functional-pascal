# ConfirmPopover

Confirm an anchored action.

![Disclosure with ConfirmPopover](../images/disclosure.png)

## Example

[View context](../README.md#example-context) · [Disclosure](../disclosure.md)

```pascal fragment=gui-view
  const Sample: View := View.Group(
    [
      View.StyledButton(
        'remove',
        'Delete',
        Nav.ButtonStyle(Popup := Nav.PopupAction.Open('question')),
        'ask'
      ),
      View.ConfirmPopover(
        'question',
        X.Question(Title := 'Delete this item?', Danger := true),
        'delete'
      )
    ]
  );
```

## Interaction and focus

Set the preceding button's Popup to `Nav.PopupAction.Open(Id)`.
Use that Id on the question. Set Title and Description for the prompt.
ConfirmLabel and CancelLabel default to Confirm and Cancel. Danger marks a destructive action.
Click Confirm or press Enter after the popup opens to send Confirm. Cancel or Escape dismisses it.

[Source](../../../../../../src/fpas/std/ui/gui/disclosure/widgets.fpas)
