# Board

Place ideas freely on a canvas and join them with lines, for mind maps,
concept maps and whiteboards. Available in **GUI**.

## Example

```pascal
unit Docs.Ui.Canvas.Board;

uses Fpas.Ui.Elements as E;
uses Fpas.Ui.Styles as S;
uses Fpas.Ui.Widgets.Canvas.Boards as W;
uses Fpas.Ui.Widgets.Editors.NodeEditors as N;

// Shows two joined ideas and maps every board proposal to the application.
// ## Parameters
// - `View`: Current pan and zoom.
// ## Returns
// A board that reports moves, new lines and deletions as events.
public function View(View: N.View): E.Element of W.Event;
begin
  return W.Board of W.Event('ideas', View,
    [
      new W.Item of W.Event(Id := 1, Bounds := new W.Rect(20.0F, 20.0F, 160.0F, 0.0F),
        Content := [E.Text of W.Event('Weekend trip')], Tone := S.Tone.Accent),
      new W.Item of W.Event(Id := 2, Bounds := new W.Rect(260.0F, 120.0F, 160.0F, 0.0F),
        Content := [E.Text of W.Event('Packing')], Tone := S.Tone.Teal)
    ],
    [new W.Link(Id := 1, From := 1, To := 2, EndCap := W.Cap.Arrow)],
    function(Value: W.Event): W.Event => Value);
end function;

end unit;
```

## Options and defaults

| Option | Default or requirement |
| --- | --- |
| `Viewport` | Supply the model's pan and zoom. `Event.Pan` proposes a new one. |
| `Item.Id / Bounds` | Unique ID and rectangle in canvas points. A width of zero is 160; a height of zero follows the content. |
| `Item.Content` | Any elements except another board, laid out at 100% and scaled with the view. |
| `Item.Tone / Fill / Border` | `Neutral` / automatic / automatic. The background is a light tint of the tone unless `Fill` is set. |
| `Item.BorderWidth / Radius / Padding` | Zero uses one point, the theme's control radius and 12. A negative border width omits the border and a negative radius draws a pill. |
| `Item.MinimumWidth / MinimumHeight` | Zero uses 64 by 32. |
| `Item.FixedSize / Locked` | `false`. A locked item can be selected but not moved, resized or deleted. |
| `Link.Id / From / To` | Unique ID and two existing items. |
| `Link.Label / EditableLabel` | Empty / `false`. An editable label is edited in place and proposed with `Event.Relabel`. |
| `Link.MaxLabelUtf8Bytes` | 255. Set a limit from one through 255 bytes for an editable label. |
| `Link.Path / Dash / StartCap / EndCap` | `Curve` / `Solid` / `None` / `None`. |
| `Link.Width / Color / Tone` | Zero uses 1.5 points. Automatic colors use the tone; `Neutral` uses the strong border color. |
| `Width / Height` | `Fill` / 480 logical units. |
| `MinimumZoom / MaximumZoom` | Zero uses 10% and 400%. |
| `Snap` | Zero. A positive step makes moved and resized items land on that grid. |
| `HideGrid / Minimap / DragSelects / ReadOnly` | `false`. |
| `Connect / Enabled` | `true`. Turn off `Connect` to leave out the handles that draw lines. |
| `ObservedSelection` | Null. Supply an empty `Selection` to observe changes. |
| `Menu` | Null. Builds the context menu for a `Target`: an item, a line or the empty canvas. |

## Interaction

CUI manages selection. Set `Options.ObservedSelection` to `new Selection()` and
store the value from each `Event.SelectionChanged` in the model. Pass that
value to the next view. `SelectedItems` lists the IDs in drawing order.
`SelectedLink` is the line ID or null. The board reports an empty selection
when the user clears it.

The wheel zooms around the pointer. Dragging the empty canvas pans it, as do
the middle button and Space with a drag; Shift or Ctrl with a drag draws a
marquee. `DragSelects` swaps the two. Drag an item to move it with the rest
of the selection and its edges to resize it; the board proposes `Event.Move`
with the new rectangle.

A hovered item shows a handle outside each side. Pull one onto another item
for `Event.Connect`, or onto the empty canvas for `Event.Drop` with the point
for a new item joined to the first. A double click on an item, or Enter on the
focused one, proposes `Event.Activate`; a double click on the empty canvas
proposes it with ID minus one and the point.

With the keyboard, Tab moves through the items, the arrow keys move the
selection, Alt and an arrow go along a line to the item joined that way, and
Shift+F10 opens the menu. Delete or Backspace proposes `Event.Delete` for each
selected item and `Event.Unlink` for each removed line, including the lines of
deleted items. Ctrl+A selects every item, F fits them all, + and - zoom, 0
returns to 100% and Escape clears the selection. Lines cannot be made from the
keyboard.

The board shares the node editor's view, so [canvas controls](canvas-controls.md)
and [live cursors](live-cursors.md) work with it. The `board` snapshot reports
the zoom as its value.

## See also

- [CUI widget inventory](../../../cui-widget-inventory.md#cui_board)
- [Widget API and types](../../../../src/Fpas.Ui/Widgets/Canvas/Boards.fpas)
- [Gallery example](../../../../examples/ui/gui/gallery/Pages/Canvas/TripBoard.fpas)
- [Node editor](node-editor.md)
- [Chapter index](README.md)

## Source files

- [Board binding tests](../../../../tests/Fpas.Ui.Gui.Cui.Tests/Editors/CuiBoardTests.cs)
- [Board gallery and selection tests](../../../../tests/Fixtures/gui-host/BoardContract.fpas)
- [Trip ideas](../../../../examples/ui/gui/gallery/Pages/Canvas/Ideas.fpas)
- `src/Fpas.Ui.Gui/Internal/Widgets/Canvas/`
  - [Board.fpas](../../../../src/Fpas.Ui.Gui/Internal/Widgets/Canvas/Board.fpas)
- `src/Fpas.Ui.Gui.Cui/Interop/Canvas/`
  - [NativeMethods.Board.cs](../../../../src/Fpas.Ui.Gui.Cui/Interop/Canvas/NativeMethods.Board.cs)
- `src/Fpas.Ui.Gui.Cui/Widgets/Canvas/`
  - [CuiWindow.Board.Types.cs](../../../../src/Fpas.Ui.Gui.Cui/Widgets/Canvas/CuiWindow.Board.Types.cs)
  - [CuiWindow.Board.cs](../../../../src/Fpas.Ui.Gui.Cui/Widgets/Canvas/CuiWindow.Board.cs)
- `src/Fpas.Ui.Gui.Cui/native/widgets/canvas/`
  - [board.c](../../../../src/Fpas.Ui.Gui.Cui/native/widgets/canvas/board.c)
  - [board.h](../../../../src/Fpas.Ui.Gui.Cui/native/widgets/canvas/board.h)
