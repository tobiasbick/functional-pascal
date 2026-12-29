# File controls

Import `Std.Ui.Gui.Files` and pass a `Scene` to [Files](widgets/files.md).
The scene supplies the local ID, the current item and a function that converts each event to an application message.

## Browser and dialog

`Browse` shows the current directory by default. The folder path must fit in 1024 UTF-8 bytes including the terminator.
Use `Filter` for patterns such as `*.png;*.jpg`. Enable `Folders` to hide files or `Hidden` to include hidden entries.
Set `NoPlaces` to hide the sidebar. Type to jump to a name. Backspace goes up one level.
Commit the browser from `Browsed` to keep its path, selection and error flag.
Double-click a file or press Enter to receive its path in `Picked`.

`Pick` opens a dialog when `Visible` is true. Set `Save` to edit a name or `Folders` to choose a directory.
The optional title, start folder, name, filter and filter label use CUI defaults when empty.
On `Closed`, hide the dialog and keep drawing the closed control. An empty path means cancellation.
The application decides what to do with the chosen path.

On the web, [file controls](../../../program-structure/compiler/web-widgets.md#select-files) use the latest browser selection.
Users can choose files or a folder. The browser lists the selected entries without revealing their operating system paths.
Enable [browser file access](browser-files.md) to read bytes or request a save from the UI session.

## Project tree

`Table` displays Name, Size and Kind. Use stable row indices and −1 for missing links or a missing cursor.
Set `Tree.Sort` to `Some(Data.Sort(Clearable := true))` to enable header sorting.
Use the sort in the returned tree to reorder sibling links. Keep the original links to restore them when the column becomes −1.
Link each row exactly once from the root through child and sibling indices. Each child must identify its parent.
Enable guides or dragging as needed. Use Shift or Ctrl to select several rows. Escape cancels a drag.
Type a prefix to find a row. Right-click or press Shift+F10 to open its menu.
A command can supply a glyph, divider, disabled state and text to copy.

Commit `Edited.Value` to keep the cursor, selection, expanded folders and new links.
Read `Moved` for the moved indices and `Activated` for the row chosen with Enter or a double click.
Use `Target` and `Action` for the row and menu index. Missing indices have value −1.

## Terminal

`Terminal` renders ANSI output and a prompt. An empty prompt selects the CUI default.
The frame buffer holds 65536 bytes and 1024 line records. Keep the transcript in the model.
On `Submit`, append the command and its result. Up and Down recall input. Ctrl+L sends `Clear`.
Drag to select text. Ctrl+C copies the selection or sends `Interrupt` when nothing is selected.
The control does not start a system shell.

[Types](../../../../../src/fpas/std/ui/gui/files.fpas) ·
[Renderer](../../../../../src/fpas/std/ui/gui/files/widgets.fpas) ·
[CUI imports](../../../../../src/fpas/std/ui/gui/files/native.fpas) ·
[Behavior tests](../../../../../tests/native/gui/filechecks.fpas)
