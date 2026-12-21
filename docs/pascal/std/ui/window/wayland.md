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
Physical key events do not need a text layout. The adapter closes the keymap descriptor.
Only a held repeating key schedules a repeat deadline.

The owner dispatches pending events, prepares a display read and flushes requests.
It reads events when the descriptor is readable. Otherwise it cancels the prepared read.
This includes a wake from the application and a timeout.
A connection failure ends the loop through a window error.

## Display limits

The compositor controls placement and physical resolution.
A [borderless request](display.md) specifies an output preference.
Confirmation means that a configure reported the requested fullscreen state.
Use `Displays` after surface entry to check the actual output.
A request can time out after two seconds or end when the selected output disappears.
`ModeRequest.Fullscreen` returns `ModeUnsupported`. The adapter cannot change the monitor resolution.

## Source

- [Protocol signatures and argument layouts](../../../../../src/fpas/std/ui/window/wayland/protocol.fpas)
- [Connection and output state](../../../../../src/fpas/std/ui/window/wayland/layout.fpas)
- [Proxy calls and callbacks](../../../../../src/fpas/std/ui/window/wayland/client.fpas)
- [Pointer and keyboard events](../../../../../src/fpas/std/ui/window/wayland/input.fpas)
- [Configure serials, scale and geometry](../../../../../src/fpas/std/ui/window/wayland/configure.fpas)
- [Registry, seat and shell dispatch](../../../../../src/fpas/std/ui/window/wayland/listeners.fpas)
- [Read preparation and dispatch](../../../../../src/fpas/std/ui/window/wayland/connection.fpas)
- [Connection and toplevel lifetime](../../../../../src/fpas/std/ui/window/wayland/desktop.fpas)
- [Output capabilities and fullscreen](../../../../../src/fpas/std/ui/window/wayland/modes.fpas)
