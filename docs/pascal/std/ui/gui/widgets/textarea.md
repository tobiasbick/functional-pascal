# TextArea

Edit text that can include line breaks. Supply an ID, all current lines as one string and a handler.

![Notes occupies a multiline editor on the left.](../images/controls.png)

## Example

[View context](../README.md#example-context) · [Host support](../../inventory.md)

```pascal fragment=gui-view
  const Sample: View := View.TextArea(
    'notes', 'Prepare the release.' + #10 + 'Review the build.', function(Notes: string): string;
    begin
      return Notes;
    end function
  );
```

## Interaction

Focus the editor and press Enter to insert a line break. Commit the complete changed string.

## Focus and limits

Use a scoped ID for focus. Keep a separate save action when users must confirm changes. Values must be free of NUL characters.

[Desktop views](../views.md) · [Renderer tests](../../../../../../tests/native/gui/renderer.fpas)
