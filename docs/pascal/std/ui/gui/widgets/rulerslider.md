# RulerSlider

Measure a value on a graduated scale.

![Pickers with RulerSlider](../images/pickers.png)

## Example

[View context](../README.md#example-context) · [Pickers](../pickers.md)

```pascal fragment=gui-view
  const Sample: View := View.RulerSlider(
    'height',
    172.0,
    P.RulerStyle(Label := 'Height', Minimum := 120.0, Maximum := 220.0, Suffix := 'cm'),
    function(Value: float32): string;
    begin
      return 'changed';
    end function
  );
```

## Interaction and focus

Drag the scale under the marker. Arrow keys move one step. Shift with an arrow moves one major interval.
Set Minimum below Maximum and keep the value in range. Step, MajorEvery and Spacing
default to one unit, ten ticks and nine points when zero.
Keep the scale below 16,777,216 intervals so each tick has a distinct single-precision index.
Set Tenths for one decimal place. Suffix shows the unit. Width sets the requested extent.

[Source](../../../../../../src/fpas/std/ui/gui/pickers/widgets.fpas)
