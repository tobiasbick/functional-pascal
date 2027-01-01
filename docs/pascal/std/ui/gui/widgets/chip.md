# Chip

Toggle an independent choice in a compact row.

![Selection page with Chip](../images/selection.png)

## Example

[View context](../README.md#example-context) · [Host support](../../inventory.md)

```pascal fragment=gui-view
  const Sample: View := View.Chip(
    'design', 'Design', true,
    function(Value: boolean): string;
    begin
      return 'changed';
    end function
  );
```

## Interaction

Click the chip to toggle its check mark.
Store one boolean per chip.
Put the chips in a row with wrapping enabled.

Tab to the chip and press Space to toggle the boolean value.

[Source](../../../../../../src/fpas/std/ui/gui/selection/widgets.fpas) · [Tests](../../../../../../tests/native/gui/inputchecks.fpas) · [Selection controls](../selection.md)
