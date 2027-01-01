# Game input and focus

Use [game controls](ui.md) to handle a [window event](../ui/window/events.md) before the world.
The UI owns focus, pointer capture, selection, panel flags and scroll positions.
Keep inventory, movement and simulation time in the [game model](../game.md).

## Bind controls to a game

Set `Desktop.Application.Controls` to `Some(Binding)`.
Use `Ui.Binding of [TModel, TAction]` with the same model and action types as the game.

| Field | Supply |
| --- | --- |
| `Initial` | Start with `Ui.State()` or supply local state for the first frame. |
| `PauseDialog` | Optional dialog ID for the [application pause](#pause-with-a-dialog). The empty default keeps dialogs independent of simulation time. |
| `View(Model, Local, Viewport)` | Return a page for the committed model, current UI snapshot and neutral viewport. |
| `Update(Item, Local, Model, Display)` | Check one signal against the current model and the displayed scene. Return a `Ui.Reply of [TAction]`. |

The desktop loop starts a [model, view and update (MVU) session](../ui/mvu.md) on the window thread.
The owner applies input, requests and successful presentations in order. It uses the same event loop and renderer as the game.

### Handle a signal

| `Signal` | Meaning |
| --- | --- |
| `Activate(Id)` | A button or item received a click, Enter or Space. |
| `Choose(Id, Index)` | The player confirmed a zero-based list or menu row. |
| `Drop(Source, Target, X, Y)` | The player released an item over an enabled slot or over the world. The empty target means the world. |

Pass the original drawable coordinates of a world drop to [`Display.PickCell`](projection.md#select-a-displayed-cell).
Check that the cell exists and can receive the item. Check the rules again when the game commits the transfer.
The model can change between the display, the release and the next step.

Use the three fields of `Reply` independently.

- `Changes` holds local requests in commit order. An empty reply rejects the signal.
  A rejected drop still consumes the release.
- `Action` holds at most one accepted game command. Use `Some(Value)` to send it to the next step.
  The event sequence orders commands with the same target. Record these actions for replay.
- `Close` asks the desktop loop to exit after the local requests. A close suppresses the action.

The desktop loop calls the world route only for an unconsumed event.
Hover, scrolling and opening a panel can request a redraw without advancing the simulation.
By default a dialog blocks input while real-time ticks continue. Use [`PauseDialog`](#pause-with-a-dialog) to stop the clock.

### Request a local change

| `Change` | Effect |
| --- | --- |
| `Panel(Id, Visible)` | Set a flag. Read `Local.IsOpen(Id)` to include a group in the view. |
| `Focus(Id)` | Request focus. Use an empty ID to clear ordinary focus. |
| `Open(Id)` | Cancel capture, save focus and enter one modal dialog. Return a [dialog layer](ui.md#position-controls) with this ID. |
| `Dismiss` | Leave the dialog and restore the saved focus if the control can still take focus. |
| `Select(Id, Index)` | Set the local row. Read it with `Selected(Id)`. The default is zero. |
| `ScrollTo(Id, Offset)` | Set a vertical offset in grid pixels. Read it with `Offset(Id)`. |

The displayed layout limits the selection and offset to the available content.
For a list that also follows map selection, supply the map row in `Control.Selected` while the list lacks focus.
Set it to `None` while the player uses the keyboard. See the [orders panel](harbor.md#choose-an-order).

## Use the displayed layout

For a custom loop, start an owner with `Ui.Session.Start(Ui.State())`. Keep it on the window thread.
Read `Owner.Snapshot()` to [prepare a frame](ui.md#prepare-a-frame).

1. Call `Ui.Present(var Owner, Screen, Report)` with the proposed layout and its graphics report.
   Only `Presented` with a matching viewport replaces `Owner.Displayed()`. A resize or retry alone leaves it unchanged.
2. Keep the [scene display](scene2d.md#use-the-displayed-frame) from the same submission.
   `Layout.Hit(X, Y)` returns the frontmost target or the empty string. `RowAt(Id, X, Y)` returns a row or −1.
   Both use drawable coordinates. Right and bottom edges are exclusive.
3. Choose one routing operation per event.
   `Ui.Route(var Owner, Event)` returns a `Delivery` with `Consumed`, `Redraw` and an optional `Message`.
   Handle the signal and call `Ui.Apply(var Owner, Request)` for each local change. Redraw after a request.
4. To use the binding callbacks, call `Ui.Dispatch(var Owner, Controls, Event, Model, Display, Target, Sequence)` as the routing operation.
   Supply a positive target step and a nonnegative sequence number.
   `Dispatch` calls `Update` only for a signal with a matching displayed viewport.
   Its `Decision` contains `Consumed`, `Redraw`, `Close` and an optional `Input` for the game queue.
5. Call `Ui.Close(var Owner)` when the loop ends. Repeated closes are safe. Check `Owner.IsOpen()` before sending another event.

## Navigate with the keyboard

| Key | Effect |
| --- | --- |
| Tab or Shift+Tab | Cycle forward or backward through enabled controls in the current layer. Reveal a child inside a scroll area. |
| Up or Down | Move by one row in a list or menu, or by one wheel step in a scroll area. |
| Home or End | Move to the first or last row, or to the top or bottom of a scroll area. |
| Page Up or Page Down | Move by one page. |
| Enter, keypad Enter or Space | Activate a button or item, or confirm a row. A repeated press cannot activate twice. |
| Space or Shift+Space in a scroll area | Scroll one page forward or backward. |
| Escape | Cancel capture first. Otherwise dismiss the dialog. With neither active, the game receives Escape. |

A dialog takes exclusive keyboard, pointer and wheel input. The first available control receives focus.
Tab stays inside the dialog. Only one dialog can be open at a time.
Input stays blocked while the visible dialog and the requested dialog differ.
The window can still close, report focus changes and request a new frame.

## Pause with a dialog

1. Set `PauseDialog` to the ID of a `Dialog` control.
2. In the view, include the dialog and its buttons when `Local.Modal` matches the ID.
3. Return `Host.Command.Pause(true)` to open the menu. A restored pause opens the same dialog on startup.
4. Return `Ui.Change.Dismiss` for the resume button. Escape also dismisses the dialog.

Opening this dialog through the UI pauses the simulation. Closing it clears the explicit pause.
A hidden surface still suspends the game. Other dialogs can stay open while time advances.
If the world uses held directions, queue a key reset before opening the menu.
The [Night Mail delivery](jump.md) clears the keys this way because the menu owns subsequent releases.

## Drag or cancel an item

1. Press the primary button on an enabled `Item`. `Capture` identifies the source.
   Motion away from the press point starts the drag. The UI draws the item near the pointer.
2. Move across the map. Only the UI receives these pointer events.
   An ordinary button needs a release on the same target. A list also needs the same row.
3. Release over a slot or the visible playfield. A dialog, disabled target, letterbox margin or unrelated control prevents a world drop.
   A release without movement on the source activates the item.
4. To cancel, press Escape. Loss of focus, event overflow, a new dialog or a missing or disabled source also ends capture.
   The release from a cancelled press stays with the UI. Focus loss and overflow also reach the world so it can clear held keys.

The wheel scrolls the first enabled scrollable target with excess content, starting under the pointer and moving up its parents.
A full notch is 120 units. The UI keeps fractions between events and clips children to the visible area.
Use the scroll bar to move directly to a position. Drag its handle to keep scrolling outside the control.
Clicking the bar cannot confirm the adjacent row. A shrinking page releases the handle when the content fits.

[Local state and signals](../../../../src/fpas/std/game/ui/interaction.fpas) · [MVU routing](../../../../src/fpas/std/game/ui/routing.fpas) ·
[Focus](../../../../src/fpas/std/game/ui/focus.fpas) · [Keyboard](../../../../src/fpas/std/game/ui/keyboard.fpas) ·
[Pointer](../../../../src/fpas/std/game/ui/pointer.fpas) · [Tests](testing.md#check-game-controls)
