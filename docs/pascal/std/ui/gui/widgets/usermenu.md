# UserMenu

Open an account menu.

![Actions with UserMenu](../images/actions.png)

## Example

[View context](../README.md#example-context) · [Actions](../actions.md)

```pascal fragment=gui-view
  const Sample: View := View.UserMenu(
    'account',
    'Maya',
    'Design',
    'online',
    [Nav.MenuEntry.Item('Profile', Icons.User, 'Ctrl P', false, false)],
    function(Index: int64): string;
    begin
      return 'selected';
    end function
  );
```

## Interaction and focus

Supply an ID, name, detail line, status and menu entries. The avatar uses initials.
Use `online`, `busy` or `away` for the status dot. Other values give a gray dot.
Click the trigger or press Enter with focus. Use arrows to navigate and Escape to close.
The handler receives the zero-based entry index. Separators occupy an index.

[Source](../../../../../../src/fpas/std/ui/gui/actions/widgets.fpas) ·
[Native tests](../../../../../../tests/native/gui/actionchecks.fpas)
