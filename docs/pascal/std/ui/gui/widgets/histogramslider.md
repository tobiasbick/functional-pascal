# HistogramSlider

Filter a distribution with two handles.

![Pickers with HistogramSlider](../images/pickers.png)

## Example

[View context](../README.md#example-context) · [Pickers](../pickers.md)

```pascal fragment=gui-view
  const Sample: View := View.HistogramSlider(
    'price',
    [2.0, 4.0, 3.0],
    Selection.Interval(Low := 40.0, High := 160.0),
    P.HistogramStyle(Label := 'Price', Minimum := 0.0, Maximum := 240.0, Dollars := true),
    function(Value: Selection.Interval): string;
    begin
      return 'changed';
    end function
  );
```

## Interaction and focus

Supply at least one nonnegative bin and an ordered pair of handles within Minimum and Maximum.
Drag either handle to change the interval. Use Height for the plot and Dollars for whole dollar labels.
The control sends the new bounds. The application supplies any text below the plot.

[Source](../../../../../../src/fpas/std/ui/gui/pickers/widgets.fpas)
