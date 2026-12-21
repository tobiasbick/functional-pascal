# Display selection and fullscreen

[Step 1.6](README.md#implementation-sequence) adds a reversible change to a confirmed window state.
Only the window owner can request a change. The Vulkan presenter observes the result.

## Sizes and identity

| Value | Meaning | Example |
| --- | --- | --- |
| Client size | Window content in logical units | 960 × 540 |
| Drawable extent | Actual pixel dimensions for the surface | 1920 × 1080 at scale 2 |
| Render resolution | Pixel grid chosen by the application in [milestone 2](../graphics.md) | 640 × 360 scaled by 3 |
| Monitor mode | Physical output dimensions and refresh rate | 2560 × 1440 at 60 Hz |

Changing the render resolution leaves the desktop untouched.
Select the swapchain extent from surface capabilities and the current drawable pixels.
Keep the size and scale in the same revision. Convert input with the transform from the displayed frame.

Give each topology snapshot a generation. Each display has an opaque ID, label, active mode and capabilities.
Include desktop bounds, work area, scale and selectable modes where available.
A mode ID identifies the exact native choice. Preserve fractional refresh rates as a ratio when available.
An unknown rate remains unknown. Do not equate 60 Hz with 60000/1001 Hz.
Allow negative desktop coordinates. Invalidate old IDs when the topology changes.

## Public modes

| Requested mode | Effect | Platform limit |
| --- | --- | --- |
| `Windowed` | Restore a decorated, resizable client and its saved placement. | A compositor can choose position and decoration. |
| `Borderless(Display)` | Request fullscreen on that display at its current desktop mode. | The window manager confirms placement and state. |
| `Fullscreen(Display, Mode)` | Temporarily switch the output to an enumerated mode and cover it. | Requires explicit permission from the display system and successful readback. |

Expose separate capabilities for fullscreen, output targeting, positioning and physical mode changes.
A mode change does not promise exclusive GPU ownership. VSync is a separate [presentation setting](vulkan.md#select-a-swapchain).
A rejected physical change returns `ModeUnsupported` or `ModeRejected`. The caller can explicitly request borderless mode afterwards.
Do not report an unconfirmed request as success.

## Transition protocol

1. Validate the output generation, mode ID and capabilities. Reject overlapping changes with `Busy`.
2. Save the last confirmed state. On the first departure from windowed mode, also save the original placement, style and scale.
3. Issue a request ID. Pause new presentation during the change. Continue processing close, focus and display events.
4. Ask the platform to apply the change. Wait for confirmation against one monotonic deadline.
   Record intermediate resizes. Wait for explicit confirmation of fullscreen.
5. Read the actual state. On success, update the snapshot and notify the renderer once for the latest extent.
6. On rejection or timeout, reverse completed actions in reverse order. Report the resulting state and original failure.
   If restoration fails, report `RestoreFailed` with both causes. Reconcile any late native events with the actual state.
7. Emit one terminal result per accepted ID. Close cancels pending requests and runs restoration before window destruction.

## Temporary monitor mode

- Offer only modes enumerated for the selected output. Validate again immediately before the switch.
- Save the original device configuration separately from the window rectangle.
  Record the configuration that this session applied.
- For the interactive demonstration, require confirmation within 15 seconds. Show a countdown.
  Revert on timeout, Escape, loss of focus or close. Use one-shot deadlines only during the confirmation period.
- On Alt+Tab, release the temporary mode and pause presentation if hidden.
  Require a fresh request to change the monitor again. Do not take focus from another program.
- On disconnection or an external configuration change, refresh the topology.
  Restore only a surviving output that still has the configuration owned by this session.
  Never write a stale configuration over a later user change.
- Restore the prior window within the available work area where supported. If its display disappeared, use a visible remaining display.
  If none remains, suspend presentation and wait for a topology change or close.
- Verify restoration after normal exit, early return, failed Vulkan setup and controlled cancellation.
  A forced process termination can prevent application cleanup. Never persist a temporary mode in desktop settings.

See the [Windows](windows.md#change-a-monitor-mode) and [Linux](linux.md) adapters for the platform operations.
