# Wayland windows

The [Linux adapter](linux.md) uses the installed `libwayland-client.so.0`.
It calls the exported array marshalling functions and registers FPAS dispatchers.
FPAS describes the version 1 xdg-shell interfaces and keeps their signatures alive for the connection.

## First frame

1. Read the registry and bind `wl_compositor` and `xdg_wm_base`.
2. Create the surface, xdg surface and toplevel. Set the title.
3. Commit without a buffer. Wait for the first configure.
4. Save the suggested dimensions and states. Acknowledge the surface serial before publishing the geometry.
5. Present the first buffer through [Vulkan](../../graphics/vulkan.md).

The registry barrier and first configure share a four-second deadline.
A zero size suggestion lets the client choose that dimension.
The adapter retains the last windowed size for restoration.
It tracks up to 32 outputs and uses the largest integer scale of the entered outputs when buffer scaling is available.
The drawable dimensions include this scale. Fractional scaling is outside this API.

## Dispatch

The adapter responds to shell pings and tracks pointer and keyboard capabilities on one seat.
With `zwp_pointer_gestures_v1`, the adapter converts cumulative pinch scales to relative factors.
With pointer version 5, it reads both axes and the source at the end of each frame.
When the last finger axis stops, it sends `Momentum`. On pointer leave, it cancels an active gesture.

The [text input adapter](../../../../../src/fpas/std/ui/window/wayland/composition.fpas) uses `zwp_text_input_v3` when available.
On compositors that supply only `zwp_text_input_v1`, it activates the editor on keyboard focus and applies deletions with `commit_string`.
It sends the caret rectangle, content type and UTF-8 selection offsets for the focused editor.
With version 3, the `done` event combines surrounding deletions and committed text into one edit.
It rejects deletions with stale serials or offsets inside a UTF-8 code point.
The adapter does not display temporary preedit text.

On `wl_keyboard.keymap`, it maps the `XKB_V1` descriptor with `mmap` into `libxkbcommon.so.0`, compiles the keymap and always closes the descriptor.
It tracks `wl_keyboard.modifiers` (`Shift`, `Control`, `Alt`, `Super` and layout group) and locale compose sequences.
Key presses and client-side repeats emit `Event.Kind.Text` for committed UTF-8 text outside shortcuts and control characters.
Only a held repeating key schedules a repeat deadline.
Focus loss resets active compose state. Keyboard or seat removal frees all XKB and data-device resources.

The owner dispatches pending events, prepares a display read and flushes requests.
It polls the display descriptor, wake descriptor and any active clipboard or drop pipe through `Linux.Signals.WaitWithExtra` without busy waiting.
It reads events when the display descriptor is readable. Otherwise it cancels the prepared read.
This includes a wake from the application, a pipe wakeup and a timeout.
A connection failure ends the loop through a window error.

## Desktop services and data device

Before the first commit, the adapter sends `xdg_toplevel.set_min_size` for `MinWidth` and `MinHeight` and `xdg_toplevel.set_fullscreen` if requested.
Configure events track `Maximized`, `Fullscreen` and `Resizing` states and emit `Event.Kind.State` on confirmed changes.
After the initial configure, a `Resizing` configure calls the installed `LiveRedraw` hook with drawable pixels and DPI.
`Minimize`, `Maximize`, `Restore` and `BeginMove` send `xdg_toplevel` requests, using the press serial for moves.
`SetSize` updates the stored logical client size and schedules a redraw at the active integer scale.
`PlacementOf` reports logical dimensions and confirmed state with `Positioned` set to false.
`SetPosition` returns `WindowError.Unsupported`. Without the text input protocol, `SetTextInputRect` also returns this error.
`NativeHandle` returns `NativeDisplayKind.Wayland` with the borrowed `wl_display *`.

When `wl_shm` and `libwayland-cursor.so.0` are present, the adapter loads themed cursors scaled for the active integer surface scale.
It commits cursor images on a dedicated `wl_surface` during `wl_pointer.enter` and `SetCursor`.
`SetCursor` returns `WindowError.Unsupported` if `wl_shm` or the cursor theme is unavailable.

The adapter binds `wl_data_device_manager` up to version 3 and opens a `wl_data_device` for the seat.
Selection offers (`text/plain;charset=utf-8`, `UTF8_STRING` or `text/plain`) transfer asynchronously over non-blocking `pipe2` descriptors with a timeout and byte limit.
`SetClipboard` creates a `wl_data_source` and serves owned UTF-8 bytes on `wl_data_source.send`.
Drag-and-drop offers for `text/uri-list` emit `FileHover` in scaled client pixels and read dropped `file://` URIs asynchronously into `FileDrop.Paths`.

## Display limits

The compositor controls placement and physical resolution.
A [borderless request](display.md) specifies an output preference.
Confirmation means that a configure reported the requested fullscreen state.
Use `Displays` after surface entry to check the actual output.
A request can time out after two seconds or end when the selected output disappears.
`ModeRequest.Fullscreen` returns `ModeUnsupported`. The adapter cannot change the monitor resolution.

For [software pixel presentation](../window.md#software-pixel-presentation), the adapter allocates up to three `wl_shm` buffers backed by `memfd_create` (with `mkstemp` fallback) and `mmap`.
Each `wl_buffer.release` callback marks its slot idle and schedules a redraw.
When all slots remain busy, `PresentPixels` returns `PresentStatus.Deferred` without blocking.

## Source

- [Software wl_shm pixel presentation](../../../../../src/fpas/std/ui/window/wayland/software.fpas)

- [Protocol signatures and argument layouts](../../../../../src/fpas/std/ui/window/wayland/protocol.fpas)
- [Connection and output state](../../../../../src/fpas/std/ui/window/wayland/layout.fpas)
- [Proxy calls and callbacks](../../../../../src/fpas/std/ui/window/wayland/client.fpas)
- [Pointer and keyboard events](../../../../../src/fpas/std/ui/window/wayland/input.fpas)
- [XKB keymap, modifiers and compose text](../../../../../src/fpas/std/ui/window/wayland/text.fpas)
- [Toplevel state, cursors, moves and handles](../../../../../src/fpas/std/ui/window/wayland/services.fpas)
- [Data device clipboard and drag-and-drop](../../../../../src/fpas/std/ui/window/wayland/data_device.fpas)
- [Configure serials, scale and geometry](../../../../../src/fpas/std/ui/window/wayland/configure.fpas)
- [Registry, seat and shell dispatch](../../../../../src/fpas/std/ui/window/wayland/listeners.fpas)
- [Read preparation and dispatch](../../../../../src/fpas/std/ui/window/wayland/connection.fpas)
- [Connection and toplevel lifetime](../../../../../src/fpas/std/ui/window/wayland/desktop.fpas)
- [Output capabilities and fullscreen](../../../../../src/fpas/std/ui/window/wayland/modes.fpas)
