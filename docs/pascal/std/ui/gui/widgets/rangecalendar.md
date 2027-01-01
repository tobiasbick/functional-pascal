# RangeCalendar

Select dates in an inline calendar.

![Pickers with RangeCalendar](../images/pickers.png)

## Example

[View context](../README.md#example-context) · [Pickers](../pickers.md)

```pascal fragment=gui-view
  const Sample: View := View.RangeCalendar(
    'calendar', P.DateRange(), 2, function(Value: P.DateRange): string;
    begin
      return 'changed';
    end function
  );
```

## Interaction and focus

Pass one or two months as the third argument. Use the header arrows to move between months.
Click the first day and then the last day. CUI orders the dates if you click the later day first.
Share the same model value with DateRangePicker to keep both controls in sync.

[Source](../../../../../../src/fpas/std/ui/gui/pickers/dates.fpas)
