# ColorPicker

Choose a brand color. Pass the local ID, current color and change handler.

![The brand color trigger shows a violet swatch and its hexadecimal value.](../images/inputs.png)

## Example

[View context](../README.md#example-context) · [Host support](../../inventory.md)

```pascal fragment=gui-view
  const Sample: View := View.ColorPicker(
    'brand', Inputs.Color(Red := 119, Green := 71, Blue := 255),
    function(Value: Inputs.Color): string;
    begin
      return 'color-changed';
    end function
  );
```

## Interaction and focus

Click the swatch or focus the trigger with Tab and press Enter. Use the pointer to adjust the color.
Escape closes the popup. The handler receives an Inputs.Color with byte channels.
Alpha defaults to 255. Store the proposed color in the model.
The desktop picker requires pointer input for continuous adjustment.

[Input options](../inputs.md) · [Views](../../../../../../src/fpas/std/ui/gui/views.fpas) · [Message tests](../../../../../../tests/fpas/std/ui/mvu/guiviews.fpas)
