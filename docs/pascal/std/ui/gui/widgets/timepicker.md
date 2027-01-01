# TimePicker

Choose hours and minutes in a popup.

![Pickers with TimePicker](../images/pickers.png)

## Example

[View context](../README.md#example-context) · [Pickers](../pickers.md)

```pascal fragment=gui-view
  const Sample: View := View.TimePicker(
    'time',
    P.Clock(Hour := 18, Minute := 45),
    P.TimeStyle(TwelveHour := true, MinuteStep := 15),
    function(Value: P.Clock): string;
    begin
      return 'changed';
    end function
  );
```

## Interaction and focus

Click to open the hour and minute columns. Choose an entry to send the new time.
TwelveHour adds AM and PM. The model always stores hours from 0 to 23 and minutes from 0 to 59.
MinuteStep accepts 1 to 60. Zero uses five minutes. Set Label and Width for the field.

[Source](../../../../../../src/fpas/std/ui/gui/pickers/dates.fpas)
