# JsonView

Inspect a JSON tree.

![Code with JsonView](../images/code.png)

## Example

[View context](../README.md#example-context) · [Code and JSON](../code.md)

```pascal fragment=gui-view
  const Sample: View := View.JsonView(
    Code.Document(Id := 'config', Source := '{"prefix":"ui"}'),
    function(V: Code.Inspection): string;
    begin
      return if V.Selected is Some(_) then
        V.Selected.Unwrap().Path
      else
        ''
      end if;
    end function
  );
```

## Interaction and focus

Pass a Code.Document with Id and Source. Click a value to select it.
Click an object or array to select it and toggle its children.
The tree uses pointer input and has no keyboard focus.
Malformed text displays a diagnostic and sets Valid to false.
Change receives a Code.Inspection. Store it in Current to acknowledge the change.

ExpandDepth defaults to two levels. MaxNodes defaults to 4096 values.
MaxHeight defaults to no limit. Pass zero for each default. Negative settings are invalid.
Set Plain to remove the border and background.

[Source](../../../../../../src/fpas/std/ui/gui/code/widgets.fpas)
