# CheckRow

Add a description or disable an option.

![Selection page with CheckRow](../images/selection.png)

## Example

[View context](../README.md#example-context) · [Host support](../../inventory.md)

```pascal fragment=gui-view
  const Sample: View := View.CheckRow(
    'mail', 'Email notifications', true, Selection.CheckStyle(Description := 'Monthly news'),
    function(Value: boolean): string;
    begin
      return 'changed';
    end function
  );
```

## Interaction

Click the row to toggle its value.
Set `Switcher` to true for a switch.
Set `Disabled` to true to prevent changes.

Tab focuses enabled rows. Press Space to toggle the boolean value. The default style shows an enabled checkbox.

[Source](../../../../../../src/fpas/std/ui/gui/selection/widgets.fpas) · [Tests](../../../../../../tests/native/gui/inputchecks.fpas) · [Selection controls](../selection.md)
