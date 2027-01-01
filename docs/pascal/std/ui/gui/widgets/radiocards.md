# RadioCards

Choose a location from a grid of cards.

![Selection page with RadioCards](../images/selection.png)

## Example

[View context](../README.md#example-context) · [Host support](../../inventory.md)

```pascal fragment=gui-view
  const Sample: View := View.RadioCards(
    'places', [Selection.Choice(Title := 'Local'), Selection.Choice(Title := 'Remote')], 1,
    function(Value: int32): string;
    begin
      return 'changed';
    end function
  );
```

## Interaction

Click a card or use the arrow keys on a focused card.
The handler receives its zero-based index.
Supply a nonempty array and a valid index.

Tab to a card. CUI arranges the cards in fewer columns when space is limited. The index is an int32.

[Source](../../../../../../src/fpas/std/ui/gui/selection/widgets.fpas) · [Tests](../../../../../../tests/native/gui/inputchecks.fpas) · [Selection controls](../selection.md)
