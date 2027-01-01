# Window events

For a browser, pass the selector to [`Gui.StepWithSubscriptions`](../../../program-structure/compiler/web.md#drive-the-session).
The browser supports focus, viewport, primary shortcuts, timers, background sources and dropped file names.
It maps Ctrl and Command to the primary modifier.
Widgets can claim a drop during layout. The browser sends the remaining names to `FilesDropped` after widget messages.
A browser cannot intercept the native close request or observe a native layout snapshot.
The browser host completes native window commands with `Desktop.Reply.Unavailable`.

## Desktop window events

Pass `Subscribe(Model)` to `Gui.RunWithSubscriptions`. Return an
`Events.Subscriptions of [TMsg]` from `Std.Ui.Gui.Events`. The selector reads the
committed model and describes the sources active for that model.

| Field | Delivery |
| --- | --- |
| `OnLayout` | Read a completed [layout snapshot](#observe-a-layout) on the UI thread. |
| `WindowCommand` | Send a pending [window or clipboard request](widgets/desktop.md#window-and-clipboard) to the window thread. Clear it on completion. |
| `FocusChanged` | Map a change in the window's keyboard focus to a message. The host samples focus once per frame. |
| `FilesDropped` | Map unclaimed dropped paths to a message after widget submission. The host copies valid UTF-8 paths and skips malformed paths. |
| `CloseRequested` | Intercept native close attempts and send the selected message to `Update`. The host combines requests pending for the same frame. |
| `ViewportChanged` | Map the initial size and later changes in logical points to a message. |
| `Shortcuts` | Send messages for Ctrl+letter or Command+letter shortcuts when widgets leave keyboard input available. |
| `Timers` | Deliver messages from recurring window timers. |
| `Work` | Run streaming subscriptions through the shared [MVU runner](../mvu/runner.md). |

Before drawing a frame, the host dispatches close, focus, viewport, and timer messages.
After widget submission (`Render.Submit`), the host reads any unclaimed dropped paths.
After presentation, the host dispatches shortcut messages, widget messages, and unclaimed `FilesDropped` messages in that order.
Only paths that no drop zone claimed during submission reach `FilesDropped`.
Focus subscriptions report changes from the last sampled state. They send no
initial notification.

Use an uppercase ASCII letter in each `PrimaryShortcut.Key`. On macOS
the primary modifier is Command. On other platforms it is Ctrl.
Use `View.Responsive` to change layout during a live resize.
`ViewportChanged` updates the model through the normal event loop.
[Desktop navigation](navigation.md)

A timer has a unique, nonempty `Id`, a positive `IntervalMs`, and a `Tick`
message. Adding a timer or changing its interval starts a new interval.
Keeping the ID and interval preserves the schedule and uses the latest
`Tick` value, even if the order changes. The host sends simultaneous ticks in the selected order.
Removing the timer stops it. A late frame emits one tick per
due timer and starts the next interval. The window wait uses the next due
time, so the timer can fire while the window has no input.

## Confirm a close

When `CloseRequested` is absent, a native close event ends the session normally. When it
is present, use the close message to decide whether to close. To ask for
confirmation, set a model flag and render an open
[`View.Dialog`](views.md) from that flag. Let the cancel button and native
dismissal clear the flag. On confirmation, return
`Mvu.HostAction.Close` in a host command. The owner ends the window loop and
joins the background jobs.

## Run the example

The [window events example](../../../../../examples/std/ui/gui/window-events.fpas)
shows focus, timer ticks, and dropped paths. Enter a scratch note and close
the window with its native close button. **Keep editing** preserves the note.
**Discard and close** ends the session.

```sh
bin/fpas run examples/std/ui/gui/window-events.fpas
```

See the [desktop host guide](host.md#run-the-example) for the Windows library
location.

## Observe a layout

Set `OnLayout` to a procedure that accepts an `Events.Completed` value.
Capture the model in the subscription selector. The callback sees the model used to draw that frame.
If an input event enables observation, the callback receives the first frame drawn with the updated model.
Widget messages can already have changed the next model. Wait for its own layout to verify the result.

The snapshot includes the regular frame number, logical size, DPI scale, backend and [active renderer](renderers.md#check-the-active-renderer).
It also reports window focus, redraw demand, the next wakeup and submitted controls with scoped names and bounds.
An observation does not establish visibility through nested clips or the state of a private popup.

Keep the callback short. Do not dispatch messages or request a redraw.
The host skips observations during native resize repaints.
See [OS window tests](testing.md#os-window-tests).

## Verification

The [headless tests](host.md#verification) inject native CUI focus and file
drop input. They check viewport changes, timer behavior, and close routing
with controlled inputs. They also test modal dismissal.

[Event types](../../../../../src/fpas/std/ui/gui/events.fpas) ·
[Owner event state](../../../../../src/fpas/std/ui/gui/cui/eventstate.fpas) ·
[Event checks](../../../../../tests/native/gui/eventchecks.fpas)
