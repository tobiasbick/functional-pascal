# InlineEdit

Edit text in place.

![Smart inputs with InlineEdit](../images/smart.png)

## Example

[View context](../README.md#example-context) · [Inputs](../inputs.md)

```pascal fragment=gui-view
  const Sample: View := View.InlineEdit(
    'title',
    'Q3 roadmap',
    Inputs.InlineStyle(Capacity := 128),
    function(Value: string): string;
    begin
      return 'changed';
    end function
  );
```

## Interaction and focus

Click the text or focus it and press Enter. Type to replace the selection.
Enter or a change of focus sends the changed text. Escape restores the original.
Keep the ID stable during the edit. Capacity includes the final NUL and accepts 1 to 512 bytes.
Set Font, Points and Placeholder to change the label.

[Source](../../../../../../src/fpas/std/ui/gui/inputs/smart.fpas)
