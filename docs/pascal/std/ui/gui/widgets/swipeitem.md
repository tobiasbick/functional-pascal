# SwipeItem

Reveal row commands with a drag.

![Actions with SwipeItem](../images/actions.png)

## Example

[View context](../README.md#example-context) · [Actions](../actions.md)

```pascal fragment=gui-view
  const Sample: View := View.SwipeItem(
    'task',
    [A.Swipe(Icon := Icons.Check, Label := 'Done', Tone := F.Tone.Success)],
    [],
    View.Text('Review the design tokens'),
    function(Index: int64): string;
    begin
      return 'selected';
    end function
  );
```

## Interaction and focus

Supply an ID, left and right commands and a child view. Include at least one command.
Drag horizontally to reveal commands. Click a command or swipe far enough to trigger the first one.
The handler receives a zero-based left index or 100 plus a right index.
Use at most 100 left commands. Set `Feedback` to queue a toast.
The gesture itself has no keyboard binding.

[Source](../../../../../../src/fpas/std/ui/gui/actions/widgets.fpas) ·
[Native tests](../../../../../../tests/native/gui/actionchecks.fpas)
