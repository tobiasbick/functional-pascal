# ContextMenu

Open a native command list on a secondary click.

![Overlay controls and their anchors](../images/overlays.png)

## Example

[View context](../README.md#example-context) · [Host support](../../inventory.md)

```pascal fragment=gui-view
  const Sample: View := View.Group(
    [
      View.Button('document', 'Document', 'open', true),
      View.ContextMenu(
        'actions', [
          Nav.MenuEntry.Item('Copy', Icons.Copy, 'Ctrl C', false, false)
        ], function(Index: int64): string;
        begin
          return 'copy';
        end function
      )
    ]
  );
```

## Interaction and focus

Place the menu directly after an interactive anchor with a stable ID.
The menu has its own local ID. Right-click the anchor and click an item.
Use Down and Enter to choose with the keyboard after opening. Escape dismisses the menu.
The callback receives the zero-based row index, including separators and labels.
Disabled rows cannot activate. The example sends `copy`. A shortcut label does not register a key binding.
Use [Menu](menu.md) for a keyboard-accessible trigger.

[Views](../../../../../../src/fpas/std/ui/gui/views.fpas) · [Native adapter](../../../../../../src/fpas/std/ui/gui/buttons/menus.fpas) ·
[Tests](../../behavior.md#desktop-tests)
