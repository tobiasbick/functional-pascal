# Rating

Choose a star count.

![Selection page with Rating](../images/selection.png)

## Example

[View context](../README.md#example-context) · [Host support](../../inventory.md)

```pascal fragment=gui-view
  const Sample: View := View.Rating(
    'rating', 4, 5,
    function(Value: int32): string;
    begin
      return 'changed';
    end function
  );
```

## Interaction

Click a star to set the count.
Click the selected star again to clear the rating.
Use a maximum from 1 to 16.
Zero means no rating.

CUI uses pointer input for the stars. The control has no keyboard focus. The handler receives an int32.

[Source](../../../../../../src/fpas/std/ui/gui/selection/widgets.fpas) · [Tests](../../../../../../tests/native/gui/inputchecks.fpas) · [Selection controls](../selection.md)
