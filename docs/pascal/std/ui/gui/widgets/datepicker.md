# DatePicker

Choose a calendar day. Pass the local ID, date, label and change handler.

![Due date in the Pickers card.](../images/inputs.png)

## Example

[View context](../README.md#example-context) · [Host support](../../inventory.md)

```pascal fragment=gui-view
  const Sample: View := View.DatePicker(
    'due', Inputs.Date(Year := 2026, Month := 11, Day := 14), 'Due date',
    function(Value: Inputs.Date): string;
    begin
      return 'date-changed';
    end function
  );
```

## Interaction and focus

Click the trigger or focus it with Tab and press Enter. Pick a day in the popup.
Escape dismisses the popup. The handler receives an Inputs.Date with year, month and day.
Use a valid Gregorian date in years 1 through 9999. The all-zero record means no selection.
The example sends a string. In an application, retain the proposed date in the model.

[Input options](../inputs.md) · [Views](../../../../../../src/fpas/std/ui/gui/views.fpas) · [Message tests](../../../../../../tests/fpas/std/ui/mvu/guiviews.fpas)
