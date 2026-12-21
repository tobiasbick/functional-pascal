# Win32 windows

The [window owner](../window.md) requests per-monitor DPI awareness on its OS thread.
The adapter registers a window class and uses a synchronous FPAS callback.
During `WM_NCCREATE` the callback stores the owner context in the window.
It forwards creation to the default window procedure. During `WM_NCDESTROY` it clears the association.
The context stays valid while `DestroyWindow` dispatches messages.

## Input and waiting

The adapter converts the title to UTF-16. It measures the client area with `GetClientRect`.
On `WM_DPICHANGED` it applies the suggested rectangle and reads the new size and DPI.
A minimized window reports zero drawable pixels.
`WM_PAINT` validates the update region and requests a redraw.
`WM_CLOSE` requests [orderly shutdown](events.md). The application retains the window until release.

The input adapter extracts the scan code, extended flag and previous key state.
It converts wheel coordinates from the screen to the client.
An auto-reset event and the thread message queue share one `MsgWaitForMultipleObjectsEx` wait.
A producer only signals the event. The window thread dispatches the messages.

## Display changes

The adapter enumerates monitors and reads display modes with `EnumDisplaySettingsExW`.
[Borderless mode](display.md) saves the window style and placement, removes the frame and checks the resulting bounds.
A physical request also requires focus and an exact mode from the same output.
The adapter calls `ChangeDisplaySettingsExW` with `CDS_TEST` before it requests `CDS_FULLSCREEN`.
It checks the resulting dimensions, color depth and known refresh rate.
It does not update the registry.

The owner handles restoration outside the callback. A focus or display change can end a temporary mode.
Release destroys the window, unregisters the class and restores the previous DPI context.

## Source

- [Window procedure and client geometry](../../../../../src/fpas/std/ui/window/windows/messages.fpas)
- [Class registration and lifetime](../../../../../src/fpas/std/ui/window/windows/desktop.fpas)
- [Keyboard and pointer translation](../../../../../src/fpas/std/ui/window/windows/input.fpas)
- [Message dispatch and waits](../../../../../src/fpas/std/ui/window/windows/pump.fpas)
- [Native display records](../../../../../src/fpas/std/ui/window/windows/layout.fpas)
- [Output and mode enumeration](../../../../../src/fpas/std/ui/window/windows/monitors.fpas)
- [Frame changes and temporary modes](../../../../../src/fpas/std/ui/window/windows/modes.fpas)
