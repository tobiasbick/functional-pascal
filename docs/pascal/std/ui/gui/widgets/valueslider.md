# ValueSlider

Display a number above a slider.

![Selection page with ValueSlider](../images/selection.png)

## Example

[View context](../README.md#example-context) · [Host support](../../inventory.md)

```pascal fragment=gui-view
  const Sample: View := View.ValueSlider(
    'light',
    0.0,
    100.0,
    40.0,
    Selection.SliderStyle(Label := 'Brightness', Step := 10.0, Percent := true),
    function(Value: float64): string begin
      return 'changed';
    end function
  );
```

## Interaction

Drag the handle to change the value.
Supply a nonempty label.
A zero step permits continuous changes.
`Percent` appends a percent sign to the displayed number.

Tab to the track and press an arrow key. The handler receives a float64. The default step is zero.

[Source](../../../../../../src/fpas/std/ui/gui/rendering/widgets.fpas) · [Tests](../../../../../../tests/native/gui/inputchecks.fpas) · [Selection controls](../selection.md)
