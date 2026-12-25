# Phase 1. Extend the native window for desktop use

Start with the [window API](../../../src/fpas/std/ui/window.fpas) and its [event queue](../../pascal/std/ui/window/events.md).
Keep geometry revisions, display transitions, worker signals and deadlines available to games.
Implement each desktop service in the native window adapter. Keep CUI types out of its public API.

## Separate keys from text

The window queue reports physical keys. The GUI also needs committed Unicode text.
For example, the same physical key can produce a different character after a keyboard layout change.

1. Keep key codes, press and release transitions, modifiers and repeat flags for shortcuts and games.
2. Add ordered text events with owned UTF-8 data. Preserve each commitment across callback return and queue delivery.
3. Keep composition separate from committed text. Send the caret rectangle to the input method where supported.
   CUI does not show composition text. The input method must show the preedit text in its own window.
4. Deliver navigation and editing keys as keys. Exclude control characters from the text stream.
5. On focus loss or overflow, clear held inputs, release capture and cancel incomplete composition.
   Release queued text and file paths when the queue discards an event.

| Adapter | Work |
| --- | --- |
| [Win32](../../../src/fpas/std/ui/window/windows/messages.fpas) | Decode UTF-16 surrogate pairs. Reconcile character and input method messages so a commit reaches the editor once. |
| [X11](../../../src/fpas/std/ui/window/x11/input.fpas) | Resolve key symbols and text for the active layout on the XCB connection. Check compose sequences and layout changes. |
| [Wayland](../../../src/fpas/std/ui/window/wayland/input.fpas) | Read the seat keymap before closing its descriptor. Track modifiers, layout changes, repeat and seat removal. |

Specify the supported input methods per backend. Record missing desktop services separately from regressions in existing behavior.

## Complete the desktop services

Use the [desktop commands](../../../src/fpas/std/ui/gui/desktop/host.fpas) and [GUI options](../../../src/fpas/std/ui/gui.fpas) as the inventory.

- Support minimum client size, initial fullscreen, minimize, maximize, restore, state queries and saved placement.
  Distinguish a compositor request from a confirmed state. Respect compositor control of window position on Wayland.
- Support pointer leave, capture loss and cursor shape changes. Retain the last pointer position for wheel events.
- Transfer clipboard text and dropped paths. Report hover position, hover end and drop position in logical points.
  Report unavailable operations explicitly.
- Expose borrowed native handles only for the lifetime of the owning connection.
  Review the display callback because an XCB connection and an Xlib display have different types.
- On Win32, support custom title bar hit tests, dragging, resize borders and system buttons.
  Allow a redraw of the committed view during an interactive resize. See [synchronous hooks](#add-synchronous-hooks).
- Keep a close request separate from destruction. A confirmation dialog can cancel the request and keep the window open.

## Read the clipboard

CUI reads the clipboard synchronously during a frame. X11 and Wayland transfer a selection asynchronously.
The window must therefore keep a cached copy of the clipboard text.

1. On Win32, read the clipboard when the GUI asks for it.
2. On X11 and Wayland, start a text transfer when the selection owner changes and when the window gains focus.
   Use XFixes selection events on X11 and `wl_data_device.selection` on Wayland.
3. Continue each transfer from the event loop. Replace the cached text only after a complete transfer.
4. If a transfer is pending when the GUI reads, wait for that transfer only, with a bounded timeout.
   Continue to queue other events during the wait. After the timeout, return the last complete text.
5. Limit the cached text size. Discard the cache when the window releases the connection.

If tests show a stale paste after this change, propose an asynchronous paste request for CUI upstream.

## Add synchronous hooks

Some native callbacks need an answer before they return. The event queue cannot answer them.
Add optional hooks to the window API. Keep CUI types out of their signatures.

| Hook | Caller | Result |
| --- | --- | --- |
| Caption hit test | Win32 `WM_NCHITTEST` | Caption, maximize button or client area for a point in logical points. |
| Live redraw | Win32 modal resize and move loop, Wayland configure during a resize | Present the committed view at the new size. |

The GUI answers the caption hit test with `cui_title_bar_hit_test` from the last displayed frame.
A hook runs on the owner thread inside the native callback. It must not drain the queue, dispatch messages or start jobs.
Prevent nested hook calls. Games can leave both hooks unset.

On X11 and Wayland, start a window move from the event loop instead.
After a pointer press on the caption, the GUI calls the window move command with the press serial or time.

## Acceptance

Extend the [window checks](../../pascal/std/ui/window/testing.md) with portable queue tests and live desktop probes.
Run each probe on Win32, X11 and Wayland. Record the backend and any unsupported capability.

- Enter accented text, a character outside the basic multilingual plane and a repeated key. Change layouts during the session.
- Test clipboard ownership across processes, a dropped path, pointer capture outside the window and focus loss during a drag.
- Paste immediately after another process copies text. Paste a large text and test a selection owner that never answers.
- On Win32, drag the window by a custom caption, use snap layouts on the maximize button and resize with live redraw.
- Check resize across DPI changes, minimize and restore, fullscreen exit and a rejected close followed by an accepted close.
- Fill the queue during text input. Verify cleanup, recovery and delivery of a worker wake and a close request.
- Run the existing game window tests with desktop services unused. Physical input and display transitions must retain their behavior.
