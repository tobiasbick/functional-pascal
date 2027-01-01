# EmojiPicker

Search and select an emoji.

![Smart inputs with EmojiPicker](../images/smart-emoji.png)

## Example

[View context](../README.md#example-context) · [Inputs](../inputs.md)

```pascal fragment=gui-view
  const Sample: View := View.EmojiPicker(
    'emoji',
    Inputs.EmojiState(),
    Inputs.EmojiStyle(Height := 260.0),
    function(Value: Inputs.EmojiChange): string;
    begin
      return 'changed';
    end function
  );
```

## Interaction and focus

Use the search field or category buttons to filter the grid. Pick a tone or select a glyph.
Store the returned State. Tone ranges from 0 to 5. Recent holds fewer than 256 UTF-8 bytes
with spaces between entries. A tone change sends an empty Selected string.

Leave Popup empty for an inline grid. To anchor the picker, use the same popup ID
as the preceding button and set Width and Height in points.
Set Remaining to the available UTF-8 bytes. Check the selection length before appending it.
The popup stays open if the selection exceeds the limit.

[Source](../../../../../../src/fpas/std/ui/gui/inputs/smart.fpas)
