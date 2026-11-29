# Command palette

Use a command palette for searchable actions across the application. Available in **GUI** and [TUI](../../tui/overlays/command-palette.md).

![Command palette in the FPAS gallery](images/command-palette.png)

## Example

```pascal
unit Docs.Ui.Overlays.CommandPalette;

uses Fpas.Ui.Elements as E;
uses Fpas.Ui.Widgets.Overlays.CommandPalettes as W;

// Builds the command palette example.
// ## Parameters
// - `Base`: The view below the overlay.
// - `Open`: Current visibility from the application model.
// ## Returns
// The widget for the application view.
public function View(Base: E.Element of string; Open: bool): E.Element of string;
begin
  return W.CommandPalette of string('commands', Base, Open, [
    new W.Command of string('Go to Overview', 'overview', Group := 'Navigation'),
    new W.Command of string('Toggle dark mode', 'theme', Group := 'Preferences')
  ], function(Visible: bool): string => if Visible then 'open-commands' else 'close-commands' end if);
end function;

end unit;
```

## Options and defaults

| Option | Default or requirement |
| --- | --- |
| `Commands` | Each entry has a searchable `Title` and a `Message` sent on selection. `Icon`, `Group` and `Shortcut` default to null. |
| `Icon` | CUI glyph preceding the command title. |
| `Group` | Heading for consecutive commands in the unfiltered list. A blank string displays an empty heading. |
| `Shortcut` | Display-only keycap hint. Supply space-separated keys such as `Ctrl J`. |
| `UseShortcut` | true. Enables the native primary-modifier+K shortcut when no editor owns keyboard input. |
| `OnQueryChange` | Null. GUI only. Maps the search text to a message whenever it changes, including the empty text of a new opening. |

## Interaction

Type to filter commands by title, use Up or Down to move the highlight and press Enter to select. Escape or a backdrop click dismisses the palette. Each opening starts with an empty search. Selection sends both a close proposal and the command message. The application owns visibility. The host restores focus after dismissal.

Use `OnQueryChange` to offer a command made from the typed text, such as
Open for a pasted link. Store the text in the model and put that command
first in `Commands`: among equally good matches the palette keeps array
order. The search field holds 1,023 bytes. The `palette-query` snapshot
reports the text as its `Value`.

The GUI shortcut can open a palette above an active modal in its base view.
The palette owns input until it closes. An active modal that covers the palette
keeps input ownership.

## See also

- [CUI widget inventory](../../../cui-widget-inventory.md#cui_command_palette)
- [Widget API and types](../../../../src/Fpas.Ui/Widgets/Overlays/CommandPalettes.fpas)
- [Gallery example](../../../../examples/ui/gui/gallery/App/Palette.fpas)
- [Overlays](README.md)

## Source files

- [Native palette option test](../../../../tests/Fpas.Ui.Gui.Cui.Tests/Overlays/CuiPaletteTests.cs)
- [Search text test](../../../../tests/Fpas.Ui.Gui.Cui.Tests/Overlays/CuiPaletteQueryTests.cs)
- `src/Fpas.Ui.Gui/Internal/Widgets/Overlays/`
  - [CommandPalette.fpas](../../../../src/Fpas.Ui.Gui/Internal/Widgets/Overlays/CommandPalette.fpas)
- `src/Fpas.Ui.Gui.Cui/Interop/Overlays/`
  - [NativeMethods.CommandPalette.cs](../../../../src/Fpas.Ui.Gui.Cui/Interop/Overlays/NativeMethods.CommandPalette.cs)
- `src/Fpas.Ui.Gui.Cui/Widgets/Overlays/`
  - [CuiWindow.CommandPalette.Types.cs](../../../../src/Fpas.Ui.Gui.Cui/Widgets/Overlays/CuiWindow.CommandPalette.Types.cs)
  - [CuiWindow.CommandPalette.cs](../../../../src/Fpas.Ui.Gui.Cui/Widgets/Overlays/CuiWindow.CommandPalette.cs)
- `src/Fpas.Ui.Gui.Cui/native/widgets/overlays/`
  - [command_palette.c](../../../../src/Fpas.Ui.Gui.Cui/native/widgets/overlays/command_palette.c)
  - [command_palette.h](../../../../src/Fpas.Ui.Gui.Cui/native/widgets/overlays/command_palette.h)
