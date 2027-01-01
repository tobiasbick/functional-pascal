# TextInput

Edit one line of model text. Supply an ID, the current string and a handler. Put the visible label in a separate text node.

![Full name contains Maya Okafor.](../images/controls.png)

## Example

[View context](../README.md#example-context) · [Host support](../../inventory.md)

```pascal fragment=gui-view
  const Sample: View := View.TextInput(
    'name', 'Maya Okafor', function(Value: string): string;
    begin
      return Value;
    end function
  );
```

## Interaction

Click the field or request focus on `name`. Typing and Enter both send the full string. Assign it to the name field in the update.

## Focus and limits

Keep the ID stable to preserve the editor buffer. The host releases it when the editor leaves the view. Use TextArea for line breaks.

[Desktop views](../views.md) · [Renderer tests](../../../../../../tests/native/gui/renderer.fpas)
