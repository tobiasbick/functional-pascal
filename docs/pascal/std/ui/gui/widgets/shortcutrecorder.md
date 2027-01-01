# ShortcutRecorder

Record a keyboard shortcut.

![Smart inputs with ShortcutRecorder](../images/smart.png)

## Example

[View context](../README.md#example-context) · [Inputs](../inputs.md)

```pascal fragment=gui-view
  const Sample: View := View.ShortcutRecorder(
    'search', Inputs.Combo(), 'Record shortcut', function(Value: Inputs.Combo): string;
    begin
      return 'changed';
    end function
  );
```

## Interaction and focus

Activate the field and press a key combination. Escape cancels recording.
Backspace clears the binding. The placeholder appears when Key is zero.
Use CUI key numbers from 0 to 73. Combine the modifier bits for Shift (1), Ctrl (2),
Alt (4) and Super (8). Store the returned combo in the model.

[Source](../../../../../../src/fpas/std/ui/gui/inputs/smart.fpas)
