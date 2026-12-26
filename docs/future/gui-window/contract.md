# Phase 0. Define how FPAS drives CUI

The desktop host or game loop owns the window thread.
Only that host can wait for events, change native state, schedule a frame, present it or end the session.
Use the [CUI core interface](../../../third-party/cui/upstream/cui.h) without `cui_app_*`.

## Route each event once

FPAS records an event's destination before it allows a default action.
Keep the delivery order of the [window queue](../../pascal/std/ui/window/events.md), including its priority for close and wake signals.

| Input | FPAS decision |
| --- | --- |
| Native close or custom close button | Use one close path. Combine pending requests. Let the active close subscription decide whether to continue. Close by default. |
| Geometry, redraw, wake or timer | Update host state, drain work or schedule a frame. These events have no widget action. |
| Focus loss or overflow | Cancel capture, held actions and pending composition. Reset input state in every affected layer. |
| Key | Check eligible host shortcuts before CUI defaults. Respect modal scope and focused editors. Keep the owner through repeats and release. |
| Committed text | Route each commit separately to its text target. A handled key alone cannot suppress a text commit. |
| Pointer or wheel | Honor capture within the active scope. Otherwise test the visible GUI. Block fallthrough outside a modal dialog. |
| File drop | Give the target widget first refusal. Deliver only unclaimed paths to `FilesDropped`. |

For an overlay, offer remaining input to sprite controls and then to the game world.
Treat `cui_wants_mouse` and `cui_wants_keyboard` as hints. FPAS tracks capture and modal scope.
If a target disappears or a modal dialog excludes it, cancel its gesture. Never send its release to a new target.
State updates such as clearing a held key must never trigger a second action.

## Bound the work per frame

Keep owned input in FPAS until its turn. Split batches before CUI can merge distinct actions or change their order.
For example, finish a click that changes focus before routing text to the new editor.
Separate drops at different positions. Keep consecutive key transitions distinct when their order affects an action.
Process remaining work before sleeping. Service close requests and worker replies between batches.

The [vendored core](../../../third-party/cui/upstream/cui.c) uses a 256-byte text buffer including the terminator.
It accepts at most 64 paths per frame. Check both limits before delivery.
Carry complete text commits to the next frame when space runs out.
If one commit or drop exceeds a limit, preserve the complete operation or report the failure explicitly.
Never truncate a UTF-8 sequence or silently lose paths.

## Restrict callbacks

During a CUI call, FPAS can answer from a snapshot, record a request or service a texture operation.
Callbacks must never wait for desktop services, pump events, submit another frame, dispatch MVU messages or change a native window.
Copy borrowed data before the callback returns. Apply [platform requests](host.md#handle-cui-callbacks) once after the frame.
Only FPAS decides when a redraw request or timer leads to another frame.

## Track the displayed frame

Keep the committed model, the completed CUI layout and the last successfully presented frame separate.
Associate each presentation with its surface revision, scale, hit regions, modal scope and caption regions.
Publish these together only on success. Use this snapshot for desktop and game input.
An [OnLayout observation](../../pascal/std/ui/gui/subscriptions.md#observe-a-layout) reports layout completion only.

After a deferred presentation, CUI can hold a newer layout than the user sees.
Keep the displayed snapshot and retry presentation without repeating input, widget messages or platform commands.
If CUI cannot target the displayed layout, hold new hit-dependent input until the layouts agree.
Cancel an obsolete gesture explicitly if its target cannot be recovered. Continue to handle close, focus loss and wake signals.

## Acceptance

Record the [reference results](migration.md#record-the-reference-results).
Use a small core probe and a recording presenter before implementing the native adapters.
Simulate clipboard completions, clock changes and presentation results. Repeat these scenarios with the real services in later phases.
Trace the input sequence, destination, consumed action, frame number, geometry revision and presentation result.

- Consume Tab in FPAS and then allow it through. Verify zero and one focus moves respectively.
- Route two clicks and a text commit in order. Check a full text buffer and an oversized commit.
  Drop 65 paths and verify complete delivery or an explicit failure.
- Drop on a widget and outside it. Check one recipient per drop.
- Delay a paste, change the target and complete the transfer. Verify that neither editor receives stale text.
  Repeat with the same target and verify one insertion.
- Defer a resize frame between press and release. Verify that the new layout cannot receive the old click.
- Run an animation and then stop it. Verify bounded frame frequency and an indefinite idle wait without timers.

Record which rules FPAS can enforce with the current API.
Identify any required CUI changes for deferred paste, input limits or access to hit regions.
Define a test for each gap before starting the dependent work.
