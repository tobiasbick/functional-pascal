# Select

Choose one item. Supply the ID, labels, selected index, style and change handler.

![Country has a selection. Language shows its placeholder.](../images/inputs.png)

## Example

[View context](../README.md#example-context) · [Host support](../../inventory.md)

```pascal fragment=gui-view
  const Sample: View := View.Select(
    'language', ['C99', 'Zig'], -1,
    Inputs.SelectStyle(Label := 'Language', Searchable := true),
    function(Value: int64): string;
    begin
      return if Value = 0 then
        'C99'
      else
        'Zig'
      end if;
    end function
  );
```

## Interaction and focus

Click or focus the trigger and press Enter. Use the arrow keys to highlight an item.
Select it with Enter or a click. Escape closes the list. A searchable list returns focus to the trigger.
The handler receives the original zero-based index, including after filtering.

Use a nonempty list and an index in range or minus one for no selection.
Label and Placeholder default to empty strings. Searchable defaults to false.

[Input options](../inputs.md) · [Views](../../../../../../src/fpas/std/ui/gui/views.fpas) · [Message tests](../../../../../../tests/fpas/std/ui/mvu/guiviews.fpas)
