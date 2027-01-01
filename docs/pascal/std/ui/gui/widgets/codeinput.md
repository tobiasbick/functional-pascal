# CodeInput

Edit a fixed number of boxes. Supply the ID, partial code, box count, completion notice and change handler.

![The first three of six verification boxes contain digits.](../images/inputs.png)

## Example

[View context](../README.md#example-context) · [Host support](../../inventory.md)

```pascal fragment=gui-view
  const Sample: View := View.CodeInput(
    'code', '418', 6, 'Code entered',
    function(Value: string): string;
    begin
      return Value;
    end function
  );
```

## Interaction and focus

Click or press Tab to focus. Type or paste ASCII letters and digits. Backspace removes the last character.
Escape releases focus. The handler receives each changed string, including partial codes.
CUI accepts 1 to 12 boxes. The initial text must fit.
An empty notice suppresses feedback. A changed complete code can trigger a success notice.
The control does not validate the code against a service.

[Input options](../inputs.md) · [Views](../../../../../../src/fpas/std/ui/gui/views.fpas) · [Message tests](../../../../../../tests/fpas/std/ui/mvu/guiviews.fpas)
