# CommandPalette

Find commands by title. Supply an ID, open flag, nonempty command array, choice handler and dismissal message.

![The palette groups navigation, preferences and actions.](../images/palette.png)

## Example

[View context](../README.md#example-context) · [Host support](../../inventory.md)

```pascal fragment=gui-view
  const Sample: View := View.CommandPalette(
    'commands',
    true,
    [Nav.Command(Title := 'New project', Group := 'Actions')],
    function(Index: int64): string;
    begin
      return 'create';
    end function,
    'cancel'
  );
```

## Interaction

Open the palette, type a filter, move with the arrows and press Enter. The handler receives the original zero-based index. Escape dismisses the palette.

## Focus and limits

The open palette manages search focus. Keep the node during closing. A shortcut hint is display text. Bind the actual shortcut through window events.

[Desktop views](../views.md) · [Renderer tests](../../../../../../tests/native/gui/renderer.fpas)
