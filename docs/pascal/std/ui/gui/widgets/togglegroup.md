# ToggleGroup

Toggle text styles or select alignment.

![Actions with ToggleGroup](../images/actions.png)

## Example

[View context](../README.md#example-context) · [Actions](../actions.md)

```pascal fragment=gui-view
  const Sample: View := View.ToggleGroup(
    'format',
    [A.Item(Label := 'Bold', Icon := Icons.Bold), A.Item(Label := 'Italic', Icon := Icons.Italic)],
    [true, false],
    false,
    true,
    function(Value: array of boolean): string;
    begin
      return 'format';
    end function
  );
```

## Interaction and focus

Pass one to 32 items and one flag per item. Set the first boolean option for exclusive selection.
Start with one selected item in that mode. The second option shows icons alone when available.
Use Left and Right to move focus. Click or press Enter to activate.
The handler receives the proposed flags. Store them in the model for the next frame.

[Source](../../../../../../src/fpas/std/ui/gui/actions/widgets.fpas) ·
[Native tests](../../../../../../tests/native/gui/actionchecks.fpas)
