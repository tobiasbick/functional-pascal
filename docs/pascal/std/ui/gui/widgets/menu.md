# Menu

Open a command list. Pass the ID, caption, icon, icon-only flag, rows and selection handler.

![Options and More actions at the bottom of the Buttons page.](../images/buttons.png)

## Example

[View context](../README.md#example-context) · [Host support](../../inventory.md)

```pascal fragment=gui-view
  const Sample: View := View.Menu(
    'project', 'Options', Icons.Settings, false,
    [
      Nav.MenuEntry.Label('Project'),
      Nav.MenuEntry.Item('Rename', Icons.Pencil, 'F2', false, false),
      Nav.MenuEntry.Separator,
      Nav.MenuEntry.Item('Delete', Icons.Trash, '', true, false)
    ],
    function(Index: int64): string;
    begin
      return if Index = 1 then
        'rename'
      else
        'confirm-delete'
      end if;
    end function
  );
```

## Interaction and focus

Click the trigger or focus it with Tab and press Enter. Use Up and Down to highlight an item.
Press Enter to select it or Escape to dismiss the menu. CUI manages the popup and focus.
The handler receives a zero-based row index. Labels and separators occupy positions and cannot activate.
The example sends `rename` for row 1 and `confirm-delete` for row 3.

Each item takes a caption, optional icon and shortcut hint, then the danger and disabled flags.
A shortcut hint displays text only. An icon-only trigger uses its caption as the tooltip.

[Menu renderer](../../../../../../src/fpas/std/ui/gui/buttons/menus.fpas) ·
[Views](../../../../../../src/fpas/std/ui/gui/views.fpas) · [Message tests](../../../../../../tests/fpas/std/ui/mvu/guiviews.fpas)
