# Files

Use a local browser, a path dialog, a project tree or a terminal.

![Files with the places sidebar hidden](../images/files.png)

## Example

[View context](../README.md#example-context) · [File controls](../files.md)

```pascal fragment=gui-view
  const Sample: View := View.Files(
    Files.Scene(
      Id := 'folder',
      Content := Files.Item.Browse(Files.Browser()),
      Changed := function(Value: Files.Event): string;
      begin
        return 'folder changed';
      end function
    )
  );
```

## Interaction and focus

Give each scene a local ID. Store the proposed state from `Changed` to retain navigation and selection.
The browser starts in the current folder. Click a row to select it. Press Enter to open it.
Escape dismisses a dialog. Use the arrow keys to navigate a focused tree.
Click the terminal input and press Enter to submit a command.

[Source](../../../../../../src/fpas/std/ui/gui/files/widgets.fpas) ·
[Behavior tests](../../../../../../tests/native/gui/filechecks.fpas)
