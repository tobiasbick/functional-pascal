# Field

Edit a labeled line, a project query or a multiline value. Pass the ID, current text, style and change handler.

![Full name and Email above Password, Search and About.](../images/inputs.png)

## Example

[View context](../README.md#example-context) · [Host support](../../inventory.md)

```pascal fragment=gui-view
  const Sample: View := View.Field(
    'search', '', Inputs.FieldStyle(Mode := Inputs.Kind.Search, Label := 'Search'),
    function(Value: string): string;
    begin
      return Value;
    end function
  );
```

## Interaction and focus

Click or press Tab to focus. The example sends the query on edits and Enter.
Set `FieldStyle.Badge` and `BadgeTone` to display a status at the end of the field. Omit the label to hide it.
Search adds a clear action. Multiline accepts newlines. Height sets the text area height in points.
Line is the default mode. Only Line supports Password and its reveal control.

Label, Placeholder, Icon, Hint and Validation default to empty strings.
Use Validation for an error below the field. The model supplies the message.
Set Prefix and Suffix for fixed text outside the editable value. Width sets the requested extent.
Capacity defaults to zero for a growable buffer. A positive limit counts UTF-8 bytes including the final NUL.

[Input options](../inputs.md) · [Views](../../../../../../src/fpas/std/ui/gui/views.fpas) · [Message tests](../../../../../../tests/fpas/std/ui/mvu/guiviews.fpas)
