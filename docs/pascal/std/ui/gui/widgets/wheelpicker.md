# WheelPicker

Select an item on a wheel.

![Pickers with WheelPicker](../images/pickers.png)

## Example

[View context](../README.md#example-context) · [Pickers](../pickers.md)

```pascal fragment=gui-view
  const Sample: View := View.WheelPicker(
    'day',
    ['Mon', 'Tue', 'Wed'],
    1,
    P.WheelStyle(Loop := true),
    function(Value: int64): string;
    begin
      return 'changed';
    end function
  );
```

## Interaction and focus

Drag the wheel, scroll or focus it and use Up and Down. Store the returned zero-based index.
Supply at least one item. Loop wraps at the ends. Rows defaults to five when zero.
CUI rounds even row counts up to an odd count. Use Width, JoinLeft and JoinRight for adjacent wheels.

[Source](../../../../../../src/fpas/std/ui/gui/pickers/widgets.fpas)
