# NumberInput

Edit a bounded value. Pass the local ID, current number, minimum, maximum, label and handler.

![Seats has decrement and increment buttons.](../images/inputs.png)

## Example

[View context](../README.md#example-context) · [Host support](../../inventory.md)

```pascal fragment=gui-view
  const Sample: View := View.NumberInput(
    'seats', 3.0, 0.0, 99.0, 'Seats',
    function(Value: float64): string;
    begin
      return 'seats-changed';
    end function
  );
```

## Interaction and focus

Click the field or press Tab to focus it. Type a value or click minus or plus.
Up and Down change the value by one. Hold Shift to step by ten.
CUI keeps an incomplete draft while the field has focus. Enter or loss of focus displays the accepted value.
The handler receives a float64. Supply finite bounds and a value in range.
The editor fills the available width and displays zero decimal places.

[Input options](../inputs.md) · [Views](../../../../../../src/fpas/std/ui/gui/views.fpas) · [Message tests](../../../../../../tests/fpas/std/ui/mvu/guiviews.fpas)
