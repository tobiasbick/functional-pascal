# Phase 2. Drive CUI from the FPAS event loop

The [test driver](../../../src/fpas/std/test/gui.fpas) already creates a CUI context without a window.
The [frame code](../../../src/fpas/std/ui/gui/rendering/frame.fpas) accepts a context and a view.
Use these two paths to separate widget submission from [desktop scheduling](../../../src/fpas/std/ui/gui.fpas).

## Context ownership

Create one persistent context with `cui_create` for each GUI session.
Keep editor buffers, font settings, images and focus state with the session.
Bind the [CUI interfaces](../../../third-party/cui/upstream/cui.h) before the first visible frame.

- Use `cui_set_platform` for clipboard access, cursor changes, caret placement and window buttons.
  Keep callback data alive until the context releases it. Copy borrowed strings before their lifetime ends.
- Use `cui_set_renderer` for texture creation, updates and destruction.
  Keep graphics resources outside the MVU model.
- Let headless tests supply a viewport, input and elapsed time without opening a native window.
  Share the frame code with the desktop host. Keep test inspection outside the application loop.

## Process one desktop frame

1. Drain a bounded batch of window events and mailbox replies on the owner thread.
   Preserve input order. Apply close subscriptions before releasing the window.
2. Read the confirmed geometry. Convert pointer coordinates and the viewport to logical points once.
   Pass the pixel scale to `cui_set_viewport`. Convert wheel units to lines and map button identifiers explicitly.
3. Forward key, text, focus, pointer, file hover and file drop events through `cui_input_*` before `cui_begin_frame`.
   Map window key codes and modifiers to `cui_key` and CUI modifier flags with one explicit table.
   Send committed text only. Use elapsed monotonic time in seconds. Include the time spent waiting.
4. Collect shortcuts and due subscriptions. Apply updates and select the view from the committed model.
   Apply focus and scroll requests once. Submit the view and call `cui_end_frame` once.
5. Capture layout observations after layout completes. Pass drawing commands to the [presenter](rendering.md).
   Dispatch collected widget messages after view submission. A presentation retry must never replay user actions.
6. Apply the [deferred platform commands](#handle-cui-callbacks) in their recorded order.
7. If widget messages changed the model, schedule the next frame immediately. The view must show an update without new input.
   Also schedule it if CUI requests a redraw. Otherwise wait for the next event or deadline.

During a native resize callback, redraw only the committed view.
Prevent nested frame submission. Do not dispatch messages, consume input twice or start jobs in that callback.
Defer presentation while the drawable is empty. Continue to process close requests and worker replies.

## Handle CUI callbacks

CUI calls the platform interface during view submission and in `cui_end_frame`.
The owner thread already runs the frame at that time. A callback must not change the window or the MVU model directly.

| Callback | Behavior |
| --- | --- |
| `set_cursor` | Record the last cursor shape. Apply it after the frame. |
| `set_text_input_rect` | Record the caret rectangle in logical points. Send it to the input method after the frame. |
| `set_clipboard` | Copy the text. Publish it after the frame. |
| `get_clipboard` | Return the [cached clipboard text](window.md#read-the-clipboard). Keep the returned string valid until the next call. |
| `window_frame` | Fill the frame from the last confirmed window state. Do not query the native window. |
| `window_button` | Record the button. After the frame, request minimize, maximize or restore from the window. |

Treat the close button as a close request. Send it through the close subscription. A confirmation dialog can cancel it.
Never release the window from a callback. Discard recorded commands if the session stops before the frame completes.

## Wait without polling

Use [Window.Wait and Window.Wake](../../../src/fpas/std/ui/window/host.fpas) for the desktop loop.
After a worker publishes a mailbox reply, signal the window with its wake token.
Drain the mailbox after a wake because the window can combine several signals.

Check `cui_needs_redraw` before sleeping.
Convert a nonnegative `cui_next_wakeup` interval to an absolute monotonic deadline. Round positive fractions of a millisecond up.
Choose the earliest CUI timer, MVU timer or pending presentation retry.
Pass `None` if no deadline exists. A hidden surface must not spin on an animation request.

On exit, stop and join producers before releasing their wake token.
Release editor resources and destroy the CUI context while texture callbacks remain valid.
Retire outstanding graphics work before releasing the presenter and window. Apply the same order after a partial startup failure.

## Acceptance

- Replay identical input through the [headless driver](../../pascal/std/ui/gui/testing.md) and the new host with a recording presenter.
  Compare focus, layout, editor contents, shortcut messages and widget messages.
- Trace an idle window with no timer. Verify that it stays blocked until input or a worker signal arrives.
- Check a caret timer, a tooltip, simultaneous timers and a worker reply that arrives immediately before the wait.
- Close during a pending job and during a resize. Verify one completion per action and no callback after teardown.
- Click a button that changes the model with no further input. Verify that the next frame shows the change.
- Press the custom close button, reject the confirmation and accept it next. Verify that a callback never releases the window.
- Drop a file on a drop zone and outside it. Verify the hover state and the claimed paths.
