# SpeedDial

Expand a group of creation commands.

![Actions with SpeedDial](../images/actions.png)

## Example

[View context](../README.md#example-context) · [Actions](../actions.md)

```pascal fragment=gui-view
  const Sample: View := View.SpeedDial(
    'create',
    [A.Item(Label := 'New note', Icon := Icons.FileText)],
    'Create',
    function(Index: int64): string;
    begin
      return 'selected';
    end function
  );
```

## Interaction and focus

Supply an ID, one to 16 labeled icons, a tooltip and a handler.
Click the round button or focus it and press Enter. Choose a command to send its zero-based index.
Press Escape to dismiss the open group.

[Source](../../../../../../src/fpas/std/ui/gui/actions/widgets.fpas) ·
[Native tests](../../../../../../tests/native/gui/actionchecks.fpas)
