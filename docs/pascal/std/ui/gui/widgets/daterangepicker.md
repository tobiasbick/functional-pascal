# DateRangePicker

Choose an inclusive date range in a popup.

![Pickers with DateRangePicker](../images/pickers.png)

## Example

[View context](../README.md#example-context) · [Pickers](../pickers.md)

```pascal fragment=gui-view
  const Sample: View := View.DateRangePicker(
    'range',
    P.DateRange(),
    P.RangeStyle(Width := Layout.Extent.Fixed(300.0)),
    function(Value: P.DateRange): string;
    begin
      return 'changed';
    end function
  );
```

## Interaction and focus

Click the field to open the calendar. Choose a preset or click two dates.
Set NoPresets to hide the shortcuts. Label, Placeholder and Width control the field.
Store both the first click and the completed selection. The last day is inclusive.

[Source](../../../../../../src/fpas/std/ui/gui/pickers/dates.fpas)
