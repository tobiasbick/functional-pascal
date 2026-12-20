# Terminal text editor

Use `Std.Ui.Tui.Editor` to edit text in a [terminal view](layout.md).
Store the draft in the model so that the caret and selection survive a redraw.
Keep the saved value separate if the user can cancel.

## Edit a draft

Call `Editor.Start(Value)` for one line or `Editor.StartLines(Value)` for multiple lines.
Both functions place the caret at the end and remove control characters.
`StartLines` keeps line breaks and converts CR and CRLF to LF.
`Editor.State()` starts an empty single line.

Pass the current draft and one `Console.Event` to `Editor.Apply`. Store the returned draft.
Read `Text` to validate or save the value. `Caret` and `Anchor` are zero-based Unicode scalar offsets.
They bound the selection in either direction. Equal offsets indicate an empty selection.

```pascal run
program EditName;

uses Std.Console as Console;
uses Std.Ui.Tui.Editor as Editor;

begin
  const Plain: Console.Modifiers := Console.Modifiers(Shift := false, Alt := false, Ctrl := false);
  const Shift: Console.Modifiers := Console.Modifiers(Shift := true, Alt := false, Ctrl := false);
  var Draft: Editor.State := Editor.Start('Plan A');
  Draft := Editor.Apply(Draft, Console.Event.KeyPressed(Console.Key.Left, Shift));
  Draft := Editor.Apply(Draft, Console.Event.TextEntered('B', Plain));
  Console.WriteLn(Draft.Text);
end;

end program;

```

```text stdout
Plan B
```

## Keyboard

| Key | Result |
| --- | --- |
| Left or Right | Move by one grapheme or collapse the selection to that side. |
| Home or End | Move to the start or end of the line. |
| Ctrl+Home or Ctrl+End | Move to the start or end of the draft. |
| Up or Down | Move by one line. Keep the preferred cell column across short lines. |
| Shift with a movement key | Extend the selection from the anchor. |
| Ctrl+A | Select all text. |
| Backspace or Delete | Remove the selection or the preceding or following grapheme. |
| Enter | Insert a line break in a multiline draft. |
| Printable text | Replace the selection or insert text at the caret. |

Use the [host key handler](host.md#input-and-focus) to give the active editor priority over shortcuts.
Return a message for each key while editing. Handle save and cancel in the application.
For example, save a single line with Enter, save multiple lines with F2 and discard the draft with Escape.
The editor leaves unhandled events unchanged.

## Show a field

`Editor.Field(Id, Label, Draft, Editing, Width, Height, Action)` returns a view.
Use a unique, nonempty `Id` for the label. Enter, Space or a click on the label sends `Action`.
The application decides when to set `Editing`. The host tracks focus separately.

Allow one row for the label and `Height` rows for the text. Use 1 to 32766 text rows.
Pass the available `Width` in cells. A field uses at least one column.
The field clips long lines and follows the caret during editing. It inverts selected text.
Use explicit line breaks for multiple lines. The field does not wrap text or position the caret with the mouse.

For an inline prompt, `Editor.Line(Draft, Width)` returns the line around the caret.
An underscore marks the insertion point. This string has no selection style.

## Source and tests

The [editor](../../../../../src/fpas/std/ui/tui/editor.fpas) composes text, links and layout views.
The [editor tests](../../../../../tests/fpas/std/ui/tui/editor.fpas) cover keyboard input, Unicode, selection, clipping and focus after resize.
