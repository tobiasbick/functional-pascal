# Window ownership and the event loop

[Steps 1.1 and 1.2](README.md#implementation-sequence) establish `Std.Ui.Window`.
Support one top-level window on the main OS thread first. Keep a window identity in each event.
The program chooses when to wait, update and present.

## Proposed operations

The names describe the contract for the first implementation. They are absent from the SDK.

| Operation | Inputs | Successful result |
| --- | --- | --- |
| `Open` | Title, initial client size, optional display and resize policy | A scoped `Window` on the calling thread |
| `Inspect` | Borrowed window | A snapshot with backend, confirmed geometry, scale, mode, display, focus, visibility and capabilities |
| `SetTitle` | Borrowed window and title without embedded NUL | Submit a title change to the window system. |
| `Poll` | Borrowed window | The next event or an empty option, without waiting |
| `Wait` | Borrowed window and optional absolute monotonic deadline | Input, a wake request, close or deadline expiry. Leave events for `Poll`. |
| `RequestRedraw` | Borrowed window | One pending repaint. Combine repeated requests. |
| `WakeToken` and `Wake` | Obtain a token from a borrowed window. A worker can signal that token. | Wake the owner without transferring ownership or calling the model update. |
| `Displays` and `RequestMode` | Borrowed window and, for a change, a [mode request](display.md) | A topology snapshot or a request ID |
| `RequestClose` | Borrowed window | One pending close request. Native destruction follows presenter cleanup. |

Bind the result of a successful open with `using const`. Other operations borrow it synchronously.
Use a private storage owner for mutable native state. Do not pass an owned resource as a `var` argument.
Use a private SDK unit to lend the native window description to the Vulkan surface factory.
The description is valid only while its window and connection remain live.

Return `WindowError` variants for invalid options, wrong thread, missing desktop, unsupported operation, closed window and native failure.
Reject embedded NUL, zero initial size and overflowing pixel conversions before native calls.
A later zero drawable extent is a valid suspended state.

## Event contract

| Event family | Payload and handling |
| --- | --- |
| Close and connection loss | Preserve a normal close request until the host consumes it. A lost connection ends further native work. |
| Geometry and exposure | Report logical client size, drawable size in pixels, scale and a geometry revision. A repaint can reuse the same revision. |
| Focus and visibility | On focus loss, clear held keys and buttons. Release pointer capture. Report suspension independently of focus. |
| Keyboard | Report physical key, down or up, repeat flag and modifiers. Preserve unknown codes for diagnostics. Keep text input separate. |
| Pointer | Report motion, button changes and horizontal or vertical wheel deltas. Use client coordinates with the origin at the top left. |
| Display and mode | Report the topology revision and the confirmed result for each request ID. |
| Wake | Report that work is ready. Read the actual work from the host queue. |

Use a bounded event buffer. Start with 256 entries and test a smaller capacity.
Combine consecutive motion or geometry updates only for the same window and revision where the operation permits it.
Never merge across a key, button, focus or mode transition.
Keep close and connection loss pending outside the ordinary queue.
If a native callback cannot preserve another edge, set an overflow flag and invalidate the input snapshot.
Report overflow, reset held inputs and request a full refresh. Do not invent missing clicks.

## One loop in application code

1. Drain pending native events in bounded batches. Check close and the next deadline between batches.
2. Translate events to [MVU messages](../../../pascal/std/ui/mvu.md#drive-a-session).
   Run the update on the owner. Apply [host requests](../../../pascal/std/ui/mvu.md#host-requests) after the model changes.
   Use `HostRequest.Custom` for title, display and VSync requests.
3. Keep the model free of window and presentation resources. Use value requests in a bounded queue.
   An escaping notification routine cannot capture an owned window.
4. Apply the latest geometry and display result. Mark the view dirty after exposure, input that changes the view or a completed transition.
5. Present only when dirty and drawable. Clear the dirty flag after success.
   If a newer request arrived during presentation, keep it pending.
6. If more work is ready, continue. Otherwise call `Wait` with the earliest [monotonic](../../../pascal/std/time.md) deadline.
   With no scheduled work, block without a timer. An interrupted wait preserves the original deadline.
7. On close, stop new work, settle any worker, close the MVU session and leave the presenter scope.
   Restore the display, then release the window.

For a worker wake, publish the work before signaling a native wait object.
Drain the signal and recheck the queue before sleeping. Coalesced signals must preserve all accepted work.
Give a worker only a scoped notification token. Stop and join its users before releasing the token's native object.
The first example can exercise this path with a single test worker. It needs no permanent update thread.

## Callback boundary

The [FPAS callback adapter](../../../pascal/std/interop-c.md#callbacks-and-context) only accepts a callback on a managed thread inside a C call.
Register named routines with exact ABI signatures. Keep context storage alive until the last native callback returns.
A callback can record an event or supply a required native reply.
It must never suspend, panic, run the game update or recreate a swapchain.
Test callbacks during creation, nested dispatch and destruction before exposing the window API.
If a native path violates the callback rules, isolate it in an FPAS regression case before extending that path.
