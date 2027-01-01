# RangeSlider

Edit the lower and upper limits together.

![Selection page with RangeSlider](../images/selection.png)

## Example

[View context](../README.md#example-context) · [Host support](../../inventory.md)

```pascal fragment=gui-view
  const Sample: View := View.RangeSlider(
    'price', 'Price range', 0.0, 100.0, Selection.Interval(Low := 20.0, High := 75.0),
    function(Value: Selection.Interval): string;
    begin
      return 'changed';
    end function
  );
```

## Interaction

Drag either handle.
The handler receives both endpoints.
Keep `Low` at or below `High` and both values within the bounds.

Tab to the track. Press Space to switch handles. Use the arrow keys to move the active handle. Each endpoint is a float32.

[Source](../../../../../../src/fpas/std/ui/gui/selection/widgets.fpas) · [Tests](../../../../../../tests/native/gui/inputchecks.fpas) · [Selection controls](../selection.md)
