# Reactions

Toggle reactions and counts.

![Actions with Reactions](../images/actions.png)

## Example

[View context](../README.md#example-context) · [Actions](../actions.md)

```pascal fragment=gui-view
  const Sample: View := View.Reactions(
    'votes',
    [A.Reaction(Icon := Icons.Heart, Count := 4)],
    function(Value: array of A.Reaction): string;
    begin
      return 'changed';
    end function
  );
```

## Interaction and focus

Supply a stable ID and at least one reaction. Each count includes the current user when active.
Use nonnegative 32-bit counts with room for the next change.
Click a pill or focus it and press Enter. The handler receives the updated array.
Store it in the model. CUI animates the change.

[Source](../../../../../../src/fpas/std/ui/gui/actions/widgets.fpas) ·
[Native tests](../../../../../../tests/native/gui/actionchecks.fpas)
