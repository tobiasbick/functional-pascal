# Radio

Select one item from a group of rows.

![Selection page with Radio](../images/selection.png)

## Example

[View context](../README.md#example-context) · [Host support](../../inventory.md)

```pascal fragment=gui-view
  const Sample: View := View.Radio(
    'often', 'Every change', 1, 0, 'Save as you type.',
    function(Value: int32): string;
    begin
      return 'changed';
    end function
  );
```

## Interaction

Give each row a different ID and item value.
Pass the same selected value to each row.
When you select another row, the handler receives its item value.

Tab to an option and press Space to select it. The handler receives an int32.

[Source](../../../../../../src/fpas/std/ui/gui/selection/widgets.fpas) · [Tests](../../../../../../tests/native/gui/inputchecks.fpas) · [Selection controls](../selection.md)
