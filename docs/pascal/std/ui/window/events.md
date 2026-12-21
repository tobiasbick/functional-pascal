# Window events

A [window](../window.md) owns a queue of 256 events.
Each event includes its `WindowId` and the geometry `Revision` at receipt.
The host can process a bounded batch, perform work and then call `Wait`.

| Kind | Read or do |
| --- | --- |
| `Close` | Stop new work. Release the presenter before the window. |
| `Geometry` | Read the latest size, visibility, DPI and revision with `Inspect`. |
| `Redraw` | Mark the current view dirty. Present only if the window is drawable. |
| `Focus` | Read `Focused`. On loss, discard held inputs in the application. |
| `Key` | Read `Code`, `NativeCode`, `Pressed`, `Repeated`, `Alt`, `Shift` and `Control`. |
| `Motion` | Read `X` and `Y` in client pixels relative to the top left. |
| `Button` | Read `Pressed`, `X`, `Y` and `Code`. Primary, middle and secondary have codes 1, 2 and 3. |
| `Wheel` | Read `DeltaX` and `DeltaY`. A positive notch is 120 units to the right or up. |
| `Wake` | Drain the producer queue. A single event can represent several notifications. |
| `Overflow` | Discard held inputs. Rebuild the view from the current state. |
| `Topology` | Refresh [output IDs](display.md) with `Displays`. |
| `Mode` | Match `RequestId`. Read `Completion`, `Status` and `RestoreStatus`. |

Physical key numbers use Linux input codes. The Win32 adapter translates scan set 1.
The X11 adapter assumes an evdev keymap. Unmapped Win32 keys retain their native scan code.
This API does not produce text. Ignore repeated presses for shortcuts that toggle a setting.

Move events can replace the last move in the same revision.
When the queue fills, the adapter discards the incomplete input batch, clears held keys and schedules a redraw.
Close, wake and the terminal mode result have separate slots. These events can arrive before ordinary input.

## Deadlines

Pass `None` to wait without a timer. For scheduled work, pass an absolute value from
[`Time.MonotonicMilliseconds`](../../time.md) plus the interval in milliseconds.
A false result means that the deadline expired. Interruptions preserve the original deadline.
An active display request or Wayland key repeat can have an earlier internal deadline.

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
