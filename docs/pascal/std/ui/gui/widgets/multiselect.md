# MultiSelect

Choose several items with chips and checkboxes.

![Pickers with MultiSelect](../images/pickers.png)

## Example

[View context](../README.md#example-context) · [Pickers](../pickers.md)

```pascal fragment=gui-view
  const Sample: View := View.MultiSelect(
    'langs',
    ['C', 'Go'],
    [true, false],
    P.MultiStyle(Label := 'Languages', Searchable := true),
    function(Value: array of boolean): string;
    begin
      return 'changed';
    end function
  );
```

## Interaction and focus

Give each item one selection flag. Click a chip to remove it. Open the list to
toggle checkboxes. Set Searchable to show a filter. MaxChips defaults to three
when zero. The control sends the full selection after each change.
Label, Placeholder and Width control the field. The binding omits item icons.

[Source](../../../../../../src/fpas/std/ui/gui/pickers/widgets.fpas)
