# Window events

A [window](../window.md) owns a queue of 256 events.
Each event includes `WindowId`, geometry `Revision`, `Dpi` and `Scale` (`Dpi / 96.0`) at receipt.
The host can process a bounded batch, perform work and then call `Wait`.

| Kind | Read or do |
| --- | --- |
| `Close` | Stop new work. Release the presenter before the window. |
| `Geometry` | Read the latest size, visibility, DPI, scale and revision with `Inspect`. |
| `Redraw` | Mark the current view dirty. Present only if the window is drawable. |
| `Focus` | Read `Focused`. On loss, discard held inputs and active composition in the application. |
| `Key` | Read `Code`, `NativeCode`, `Pressed`, `Repeated`, `Alt`, `Shift`, `Control`, `Super` and `Serial`. |
| `Text` | Read committed UTF-8 `Text`. ASCII control characters are excluded. |
| `Motion` | Read `X` and `Y` in client pixels relative to the top left. |
| `Button` | Read `Pressed`, `X`, `Y`, `Code` and `Serial`. Primary, middle and secondary have codes 1, 2 and 3. |
| `Wheel` | Read `DeltaX` and `DeltaY`. A positive notch is 120 units to the right or up. |
| `ScrollPhase` | Read `Phase` before the next delta. Values are `Wheel`, `Fingers`, `Momentum` and `Cancelled`. |
| `Pinch` | Multiply the current zoom by `Factor` at client position `X`, `Y`. |
| `Edit` | Replace `DeleteCp` Unicode code points at `StartCp` with `Text`. Empty text deletes the range. |
| `Leave` | Clear pointer hover state because the pointer left the client area. |
| `CaptureLost` | Cancel an active pointer drag because another window took capture. |
| `FileHover` | Read `Hovering`, `X` and `Y` in client pixels for an external file drag. |
| `FileDrop` | Read `X`, `Y` and owned `Paths` for dropped files. |
| `Clipboard` | Read `Generation` and inspect cached text with `Clipboard(Owner)`. |
| `State` | Read `State` (`WindowState.Normal`, `Minimized`, `Maximized` or `Fullscreen`). |
| `Wake` | Drain the producer queue. A single event can represent several notifications. |
| `Overflow` | Discard held inputs. Rebuild the view from the current state. |
| `Topology` | Refresh [output IDs](display.md) with `Displays`. |
| `Mode` | Match `RequestId`. Read `Completion`, `Status` and `RestoreStatus`. |

Physical key numbers use Linux input codes. The Win32 adapter translates scan set 1.
The X11 adapter assumes an evdev keymap. Unmapped Win32 keys retain their native scan code.
Use `Document.Text` with zero-based code point positions in `Anchor` and `Cursor`.
`SetDocument` returns `Ok(false)` for invalid offsets, embedded NUL or more than 4000 UTF-8 bytes.
Set `Password` to suppress the text and selection before the adapter stores them.
A `Momentum` phase indicates finger lift. The adapter does not generate extra deltas.

`Key` delivers physical presses and shortcuts, while `Text` delivers committed Unicode characters for the active layout.
Ignore repeated presses for shortcuts that toggle a setting.

Move and geometry events can replace an adjacent event of the same kind within the same revision.
When the queue fills, the adapter clears queued events, clears held keys and schedules an `Overflow` and redraw.
Close, wake, overflow and the terminal mode result use separate slots and can arrive before ordinary input.

## Owned payloads and scale

`Text` and `Paths` are owned UTF-8 values copied out when `Poll` returns the event.
The queue filters ASCII control characters (`0..31` and `127`) out of `Text` and drops empty text events.
Internal queue slots own heap buffers for queued `Text` and `Paths`.
The adapter frees those buffers on pop, queue overflow, focus or queue cleanup, and window close.

On X11 and Wayland, a file drop can contain a list of URIs.
The [decoder](../../../../../src/fpas/std/ui/window/urilist.fpas) accepts local paths such as `file:///tmp/a%20b` and `file://localhost/tmp/a%20b`.
Both yield `/tmp/a b`. It skips comments, remote hosts, invalid UTF-8 and paths with a NUL byte.

Each queued event captures `Dpi` and `Scale` at receipt for its geometry `Revision`.
Convert client pixel coordinates with the event's `Scale` so input stays aligned until a revision drains.
Focus loss and overflow clear held modifier and key states and cancel incomplete input composition.

## Deadlines

Pass `None` to wait without a timer. For scheduled work, pass an absolute value from
[`Time.MonotonicMilliseconds`](../../time.md) plus the interval in milliseconds.
A false result means that the deadline expired. Interruptions preserve the original deadline.
An active display request, clipboard transfer or Wayland key repeat can set an earlier internal deadline.

## Worker notifications

1. Obtain a `Token` on the window thread.
2. Publish the work to a [mailbox](../../execution/mailboxes.md).
3. Call `Wake(Token)` from the producer.
4. On `Wake`, drain the mailbox before waiting again.
5. Stop and join every producer before releasing the window.

The token borrows the native signal. A copy does not extend its lifetime.
Use the [MVU example](../../graphics/vulkan/example.md) for an owner that dispatches value requests.

## Source

- [events.fpas](../../../../../src/fpas/std/ui/window/events.fpas)
