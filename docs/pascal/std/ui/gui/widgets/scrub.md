# Scrub

Adjust a number by dragging.

![Smart inputs with Scrub](../images/smart.png)

## Example

[View context](../README.md#example-context) · [Inputs](../inputs.md)

```pascal fragment=gui-view
  const Sample: View := View.Scrub(
    'radius',
    12.0,
    Inputs.ScrubStyle(
      Label := 'Radius',
      Maximum := 48.0,
      Step := 0.5,
      Tenths := true,
      Suffix := ' px'
    ),
    function(Value: float32): string;
    begin
      return 'changed';
    end function
  );
```

## Interaction and focus

Set Label and supply a finite value between Minimum and Maximum.
Drag horizontally or use the arrow keys. Shift reduces the step.
Click or press Enter to type a value. Escape cancels the edit.
Set Step to zero for one percent of the range. Tenths shows one decimal place.
Suffix adds a unit. Width sets the requested extent.

[Source](../../../../../../src/fpas/std/ui/gui/inputs/smart.fpas)
