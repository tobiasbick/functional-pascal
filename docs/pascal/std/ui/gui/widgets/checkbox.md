# Checkbox

Use an independent yes or no choice. Pass the current boolean after the ID and caption.

![Email notifications is checked in Preferences.](../images/controls.png)

## Example

[View context](../README.md#example-context) · [Host support](../../inventory.md)

```pascal fragment=gui-view
  const Sample: View := View.Checkbox(
    'mail', 'Email notifications', true, function(Checked: boolean): string;
    begin
      return if Checked then
        'subscribe'
      else
        'unsubscribe'
      end if;
    end function
  );
```

## Interaction

Click the box or press Space with focus. The callback receives the proposed value. Store it in the model and supply the result on the next frame.

## Focus and limits

Request focus by local ID inside the current scope. The constructor has no third state. Use separate model fields for independent choices.

[Desktop views](../views.md) · [Renderer tests](../../../../../../tests/native/gui/renderer.fpas)
