# Slider

Let the user adjust a bounded quantity. Pass the ID, lower bound, upper bound, current value and change handler.

![Alert volume is set to 65 on a scale from 0 to 100.](../images/controls.png)

## Example

[View context](../README.md#example-context) · [Host support](../../inventory.md)

```pascal fragment=gui-view
  const Sample: View := View.Slider(
    'volume', 0.0, 100.0, 65.0, function(Value: float64): string;
    begin
      return if Value = 0.0 then
        'mute'
      else
        'audible'
      end if;
    end function
  );
```

## Interaction

Drag the thumb to change the value. The handler receives a bounded `float64`. This example classifies the value. Return a numeric message to retain the exact proposal.

## Focus and limits

Focus targets the slider ID. CUI uses `float32` precision. The range and value must fit, and the converted minimum must be below the maximum.

[Desktop views](../views.md) · [Renderer tests](../../../../../../tests/native/gui/renderer.fpas)
