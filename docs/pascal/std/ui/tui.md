# Std.Ui.Tui

Start with the [terminal handbook](tui/README.md) or [compare the two hosts](inventory.md).

Build terminal views with [Std.Ui.Tui.Views](tui/layout.md).
Use [Std.Ui.Tui.Editor](tui/editor.md) to edit text with the keyboard.
Run an application with [Std.Ui.Tui.Host](tui/host.md) or drive it in a test
with [Std.Ui.Tui.Headless](tui/host.md#headless-sessions). Use
[Std.Ui.Tui.Frames](tui/frames.md) to render and inspect cells.

For direct row drawing, import `uses Std.Ui.Tui as Tui;`.

| Routine | Result |
| --- | --- |
| `Clear(Session)` | Clears the visible screen and moves the cursor to cell (0, 0). |
| `Draw(Session, Position, Text, Appearance)` | Positions the cursor, writes up to the remaining cells on the row, and restores default appearance. |
| `Width(Text)` | Counts the display cells used by the text. |
| `Clip(Text, Columns)` | Keeps complete visible grapheme clusters up to the cell limit. |
| `EncodeStyle(Appearance)` | Returns the terminal SGR sequence for colors and attributes. |

`Clear` and `Draw` return `result of (boolean, Console.IoError)`. Positions
are zero-based. An out-of-bounds position returns `IoError.Limit`. Set
`Style.Foreground` or `Style.Background` to `Some(Rgb(...))` to select an
RGB color. Set `Bold`, `Underlined`, or `Inverse` to change the appearance.
`Style()` uses the terminal's default colors and attributes.

## Cell width

The library uses Unicode grapheme boundaries and Unicode 17.0 East Asian
Width and emoji data. Wide and fullwidth characters and emoji presentation
clusters use two cells. Ambiguous-width characters use one cell.
Combining marks within a cluster add no cells. Control-only clusters and
isolated nonspacing marks use zero cells. `Clip` omits those zero-width
clusters. It stops at a complete grapheme when the next glyph would exceed the width.
The editing helper `Std.Ui.Tui.Cells.ClipEnd(Text, Limit)` applies
the same rules from the end of the text. A terminal emulator can apply a different policy.

The [screen example](../../../../examples/std/console/screen.fpas) draws styled
rows with a wide character and a combining accent. The
[keyboard example](../../../../examples/std/console/keyboard.fpas) redraws
after resize and exercises clipping.

## Source

- [Public presentation routines](../../../../src/fpas/std/ui/tui.fpas)
- [Cell width and clipping](../../../../src/fpas/std/ui/tui/cells.fpas)
- [Terminal and cell width tests](../../../../tests/native/process/terminalexamples.fpas)
