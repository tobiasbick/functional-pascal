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
  Share the input router and frame code with the desktop host. Keep test inspection outside the application loop.

## Process one desktop frame

1. Drain a [bounded batch](contract.md#bound-the-work-per-frame) of events and mailbox replies on the owner thread.
   Handle window requests and due subscriptions. Stop before opening a frame if the session closes.
2. Set the logical viewport and scale with `cui_set_viewport` from confirmed geometry.
   Convert each pointer position once with the scale at receipt. Check its revision against the displayed frame.
   Convert wheel units to lines. Map buttons, keys and modifiers with explicit tables.
3. Apply the [routing rules](contract.md#route-each-event-once).
   Forward only GUI pointer, wheel, hover and drop events through `cui_input_*` before `cui_begin_frame`.
   Split the batch if this would move a pointer action ahead of an earlier key or text action.
4. Call `cui_begin_frame` with elapsed monotonic seconds, including the wait.
   Dispatch key, committed text and focus events with `cui_dispatch_input` before submitting widgets.
   Never send the same event through both input paths.
5. Submit the view from the committed model. Apply focus and scroll requests once.
   After widgets claim their drops, copy unclaimed paths for `FilesDropped` before `cui_end_frame` clears them.
6. Call `cui_end_frame` once. Capture layout observations and pass drawing commands to the [presenter](rendering.md).
   Publish hit regions only after [successful presentation](contract.md#track-the-displayed-frame).
7. Dispatch the recorded messages in order outside CUI. Apply [platform commands](#handle-cui-callbacks) if the session remains open.
   If the model changes, request a frame without waiting for more input.

The route callback checks the selected shortcuts and the current input owner.
Return true for a consumed key or text event. Return false to allow CUI defaults, including Tab traversal.
Focus calls notify the router after CUI updates its state. Keep physical key state accurate even for consumed shortcuts.
Record actions during dispatch. Never inject input or call MVU from the callback.
If a shortcut changes the input target, finish that batch before routing more events.

During a native resize callback, redraw only the committed view.
Prevent nested frame submission. Do not dispatch messages, consume input twice or start jobs in that callback.
Defer presentation while the drawable is empty. Continue to process close requests and worker replies.

## Handle CUI callbacks

Apply the [callback rules](contract.md#restrict-callbacks) throughout the frame.

| Callback | Behavior |
| --- | --- |
| `set_cursor` | Record the last cursor shape. Apply it after the frame. |
| `set_text_input_rect` | Record the caret rectangle in logical points. Send it to the input method after the frame. |
| `set_clipboard` | Copy the text. Publish it after the frame. |
| `get_clipboard` | Supply only [ready text](window.md#read-the-clipboard) for the current selection. Keep the string valid until the next call. |
| `window_frame` | Fill the frame from the last confirmed window state. Do not query the native window. |
| `window_button` | Record the button. After the frame, request minimize, maximize or restore from the window. |

Treat the close button as a close request. Send it through the close subscription. A confirmation dialog can cancel it.
Never release the window from a callback. Discard recorded commands if the session stops before the frame completes.

## Wait without polling

Use [Window.Wait and Window.Wake](../../../src/fpas/std/ui/window/host.fpas) for the desktop loop.
After a worker publishes a mailbox reply, signal the window with its wake token.
Drain the mailbox after a wake because the window can combine several signals.
If a batch ends with pending work, continue without waiting for another signal.

Treat `cui_needs_redraw` as a request. Combine it with model changes and native redraw requests.
For animation, use presentation feedback to pace frames.
If presentation does not block, schedule the next frame at the display refresh rate.
Use a 60 Hz fallback when the rate is unknown. Keep servicing input between frames.
Convert a nonnegative `cui_next_wakeup` interval to an absolute monotonic deadline. Round positive fractions of a millisecond up.
Choose the earliest frame, CUI timer, MVU timer, clipboard deadline or presentation retry.
Suppress drawing deadlines while hidden or minimized. Request a fresh frame on restore.
Pass `None` if no deadline exists. Never poll an idle window.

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
- Replay the [phase 0 cases](contract.md#acceptance) through both hosts. Check the recipient and action count for each event.
- Measure software animation with a nonblocking presenter. Verify pacing, prompt worker delivery and no drawing while minimized.
