# Select a display and a window mode

Use [`Window.Displays(Owner)`](../window.md) on the owner thread.
An `Output` describes a connected display. `Current` indicates that the window occupies that output.
More than one output can be current. A new Wayland surface can have no current output until the first frame.

## Choose a target

1. Read the output list. Handle an empty list.
2. Check `CanFullscreen`. If `CanTarget` is false, select the current output only.
3. To change the physical resolution, require `CanSwitch`. Select an exact `Resolution` from `Modes`.
   Use `Output.Supports(Choice)` to check the choice against that list.
4. Call `RequestMode(Owner, Request)` once. Continue processing [events](events.md).
5. Match the returned ID to `Event.RequestId` in a `Mode` event. Inspect the window again.
6. On `Topology`, discard the list and all IDs. Read the outputs again.

Each `DisplayId` includes a topology generation and an output index.
These values apply to one open window. Do not persist them in settings.
`Area` and `Work` give optional desktop rectangles with signed origins.
`CanPosition` indicates whether the desktop permits placement.
`Active` gives the current resolution when known. A choice includes its output ID and native index.
The refresh rate in Hz is `Numerator / Denominator`. Zero in the numerator means unknown.

## Requests

| `ModeRequest` | Effect |
| --- | --- |
| `Windowed` | Leave fullscreen and restore the saved window placement where the desktop permits it. |
| `Borderless(Output.Id)` | Cover the output at its desktop resolution. |
| `Fullscreen(Choice)` | Request a temporary physical mode and cover the output. |

Return to `Windowed` before changing fullscreen targets.
The desktop can refuse an operation even if it appeared in the latest list.
A rejected call returns a `WindowError` and has no completion event.
`ModeUnsupported` indicates an unavailable operation. `ModeRejected` includes a stale choice.
`Busy` means a previous request is still in progress or its result awaits delivery.

While `Snapshot.Transitioning` is true, continue to pump events. Defer new frames.
Only `Completion.Confirmed` indicates success. Handle `Rejected`, `TimedOut`, `Cancelled` and `RestoreFailed`.
Keep both `Status` and `RestoreStatus` for diagnostics. A zero native status alone cannot confirm a change.

## Temporary changes

Use an explicit user action before requesting a physical switch.
Arm a confirmation deadline after readback. The [example](../../graphics/vulkan/example.md) allows 15 seconds.
On timeout or cancellation, request `Windowed`. A confirmed change still ends with the session.
The adapters attempt to restore an owned physical mode on focus loss or release.
They check the active configuration before restoring it so that a later desktop change takes precedence.
For a visible restoration result, request `Windowed` and handle its event before releasing the window.

See [Win32](windows.md), [X11](x11.md) and [Wayland](wayland.md) for capability limits.

## Source

- [Output identities, requests and results](../../../../../src/fpas/std/ui/window/display.fpas)
- [Request IDs, deadlines and delivery](../../../../../src/fpas/std/ui/window/transitions.fpas)
