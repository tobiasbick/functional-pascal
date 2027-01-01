# TimeDial

Set hours and minutes on a clock face.

![Pickers with TimeDial](../images/pickers.png)

## Example

[View context](../README.md#example-context) · [Pickers](../pickers.md)

```pascal fragment=gui-view
  const Sample: View := View.TimeDial(
    'dial', P.Clock(Hour := 7, Minute := 25), 232.0, function(Value: P.Clock): string;
    begin
      return 'changed';
    end function
  );
```

## Interaction and focus

Pass the dial size in points as the third argument. Zero selects the CUI default.
Drag the hand to set the hour and then the minute. Click the hour or minute above the dial
to change it again. The model stores a 24-hour time.

[Source](../../../../../../src/fpas/std/ui/gui/pickers/widgets.fpas)
