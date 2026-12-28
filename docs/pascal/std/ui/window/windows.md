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
It converts wheel coordinates from the screen to the client and tracks pointer leave with `TrackMouseEvent` (`WM_MOUSELEAVE`).
The adapter enables zoom and pan on `WM_GESTURENOTIFY`.
It converts zoom distances to relative factors and reports contact, inertia and release for pan gestures.
It also accepts Ctrl+wheel as zoom when Windows identifies the source as a touchpad.
Other wheel events retain their wheel deltas and modifiers.
`WM_CAPTURECHANGED` emits `Event.Kind.CaptureLost` when another window takes pointer capture.
The adapter ignores the synchronous capture change from its own button release.
This keeps a normal click separate from a cancelled gesture.
`WM_SETCURSOR` applies the active `Cursor` shape in the client area.
`WM_GETMINMAXINFO` enforces `MinWidth` and `MinHeight` scaled by monitor DPI.
An auto-reset event and the thread message queue share one `MsgWaitForMultipleObjectsEx` wait.
A producer only signals the event. The window thread dispatches the messages.

## Text and input methods

`WM_CHAR` decodes UTF-16 code units and pairs consecutive high and low surrogates before emitting `Event.Kind.Text`.
`WM_UNICHAR` accepts UTF-32 code points and replies `1` to `UNICODE_NOCHAR` (`$FFFF`).
Both paths exclude ASCII control characters from committed text.

On `WM_IME_COMPOSITION`, the adapter queries `GCS_RESULTSTR` through `imm32.dll` (`ImmGetCompositionStringW`).
It queues the committed UTF-8 string once and clears `GCS_RESULTSTR` before forwarding to `DefWindowProcW`.
Preedit text stays in the system IME window without duplicate `WM_CHAR` commits.
For `IMR_DOCUMENTFEED`, the adapter supplies UTF-16 text and converts the selection to UTF-16 units and byte offsets.
It refuses requests for password fields or undersized buffers.
`WM_IME_ENDCOMPOSITION` and focus loss clear pending surrogate and composition state.
`SetTextInputRect` converts logical caret points to client pixels and updates `ImmSetCompositionWindow` (`CFS_POINT`) and `ImmSetCandidateWindow` (`CFS_EXCLUDE`).

## Desktop services and clipboard

`DragAcceptFiles` enables `WM_DROPFILES`, which decodes UTF-16 paths and client coordinates into `Event.Kind.FileDrop`.
Continuous `FileHover` events require an OLE `IDropTarget` implementation and are not emitted by `WM_DROPFILES`.

When `Options.CustomTitleBar` is true, `WM_NCCALCSIZE` removes the standard frame and trims maximized border overflow.
The backend requests rounded corners with `DWMWCP_ROUND` before it shows the window.
Windows 11 controls the radius and keeps maximized and snapped windows square.
Earlier Windows versions ignore the preference. Windows with a system title bar keep the system default.
`WM_NCHITTEST` resolves the 8-point resize borders and calls the installed `CaptionHitTest` hook in logical points.
For `HTMAXBUTTON`, the adapter converts non-client mouse coordinates to client pixels.
It forwards motion and left button events to the custom button and tracks non-client leave separately.
Windows handles caption dragging and double-clicks.
`WM_ENTERSIZEMOVE` and `WM_EXITSIZEMOVE` bracket modal resize and move loops.
During that loop, `WM_SIZE` and `WM_PAINT` call the installed `LiveRedraw` hook with drawable pixels and DPI.

`AddClipboardFormatListener` subscribes to `WM_CLIPBOARDUPDATE`.
When `GetClipboardSequenceNumber` changes, the callback invalidates the selection generation and queues `Event.Kind.Clipboard`.
Reads decode `CF_UNICODETEXT` outside frame callbacks during `Poll` or `RequestClipboard` and enforce the byte limit.
`SetClipboard` encodes UTF-16 with surrogate pairs and updates the owned snapshot.

`Minimize`, `Maximize`, `Restore`, `SetPosition`, `SetSize`, `PlacementOf` and `BeginMove` map to Win32 window placement and system move commands.
`SetSize` scales logical points by the monitor DPI, adjusts for the window frame unless `CustomTitleBar` is enabled, and refreshes geometry.
`NativeHandle` returns `NativeDisplayKind.Win32` with the borrowed `HWND`.

## Display changes

The adapter enumerates monitors and reads display modes with `EnumDisplaySettingsExW`.
[Borderless mode](display.md) saves the window style and placement, removes the frame and checks the resulting bounds.
A physical request also requires focus and an exact mode from the same output.
The adapter calls `ChangeDisplaySettingsExW` with `CDS_TEST` before it requests `CDS_FULLSCREEN`.
It checks the resulting dimensions, color depth and known refresh rate.
It does not update the registry.

The owner handles restoration outside the callback. A focus or display change can end a temporary mode.
Release removes the clipboard listener, destroys the window, unregisters the class and restores the previous DPI context.

The adapter caches a top-down 32-bit BGRA DIB section (`CreateDIBSection`) for [software pixel presentation](../window.md#software-pixel-presentation).
It copies damaged rows into the DIB, blits with `BitBlt` and `GdiFlush`, and falls back to `SetDIBitsToDevice` when DIB creation fails.

## Source

- [Software DIB pixel presentation](../../../../../src/fpas/std/ui/window/windows/software.fpas)

- [Window procedure and client geometry](../../../../../src/fpas/std/ui/window/windows/messages.fpas)
- [Class registration and lifetime](../../../../../src/fpas/std/ui/window/windows/desktop.fpas)
- [Keyboard, pointer and drop translation](../../../../../src/fpas/std/ui/window/windows/input.fpas)
- [UTF-16 decoding and IME support](../../../../../src/fpas/std/ui/window/windows/text.fpas)
- [Window state, placement, cursors and handles](../../../../../src/fpas/std/ui/window/windows/services.fpas)
- [Clipboard sequence tracking and UTF-16 transfers](../../../../../src/fpas/std/ui/window/windows/clipboard.fpas)
- [Message dispatch and waits](../../../../../src/fpas/std/ui/window/windows/pump.fpas)
- [Native display records](../../../../../src/fpas/std/ui/window/windows/layout.fpas)
- [Output and mode enumeration](../../../../../src/fpas/std/ui/window/windows/monitors.fpas)
- [Frame changes and temporary modes](../../../../../src/fpas/std/ui/window/windows/modes.fpas)
