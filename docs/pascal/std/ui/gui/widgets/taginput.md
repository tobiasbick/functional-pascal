# TagInput

Edit a comma-separated string. Pass the ID, committed tags, label, placeholder, byte capacity and change handler.

![Removable topic tags in the second card.](../images/inputs.png)

## Example

[View context](../README.md#example-context) · [Host support](../../inventory.md)

```pascal fragment=gui-view
  const Sample: View := View.TagInput(
    'tags', 'design, native', 'Topics', 'Add a topic', 256,
    function(Value: string): string;
    begin
      return Value;
    end function
  );
```

## Interaction and focus

Click the field or press Tab to reach its editor. Enter or comma commits a tag.
Click the removal button or press Backspace in an empty editor to remove a tag.
The handler receives the full committed string. CUI keeps the current draft.
A zero capacity uses a growable buffer. A positive capacity includes the terminating NUL.
CUI displays up to 64 tags.

[Input options](../inputs.md) · [Views](../../../../../../src/fpas/std/ui/gui/views.fpas) · [Message tests](../../../../../../tests/fpas/std/ui/mvu/guiviews.fpas)
