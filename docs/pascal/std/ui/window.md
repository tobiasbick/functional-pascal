# `Std.Ui.Window`

Open a native window and control the [event loop](window/events.md) on the main OS thread.
Use the same calls on [Windows](window/windows.md) and [Linux](window/linux.md).
A window works independently of [Vulkan presentation](../graphics/vulkan.md).
Use [`Std.Graphics`](../graphics.md) to draw textures and select world pixels with the pointer.
The first version supports one top-level window per application.

## Open a window

Save the following program as `window.fpas`. Run `fpas run window.fpas` on a desktop.
Close the window with the system close action or wait three seconds.
This program does not paint the client area.
Some Wayland compositors show a window only after presentation starts. Use the [Vulkan example](../graphics/vulkan/example.md) on these desktops.

```pascal
program WindowLoop;

uses Std.Time as Time;
uses Std.Ui.Window as Window;

begin
  using const Owner: Window.Handle := Window.Open(Window.Options()).Unwrap();
  const Deadline: uint64 := Time.MonotonicMilliseconds().Unwrap() + 3000;
  while (Time.MonotonicMilliseconds().Unwrap() < Deadline) and Window.Wait(
    Owner,
    Some(Deadline)
  ).Unwrap() do
    const Item: Window.Event := Window.Poll(Owner).Unwrap().Unwrap();
    if Item.Kind = Window.Kind.Close then
      break;
    end if;
  end while;
end program;

```

Use `case` or `try` for recoverable errors in an application.
The example uses `Unwrap` to stop on setup or connection failure.

## Configure and inspect

| Operation | Contract |
| --- | --- |
| `Open(Options)` | Bind the returned `Handle` with `using const`. The defaults request a 960 × 540 client with the title `FPAS`. |
| `Inspect(Owner)` | Read backend, fallback, window ID, geometry, DPI, scale, visibility, focus, state, mode, topology and transition state. |
| `SetTitle(Owner, Title)` | Send a new title. Embedded NUL is invalid. |
| `Poll(Owner)` | Take one event without waiting. `None` means that the queue is empty. |
| `Wait(Owner, Deadline)` | Wait for input, a signal or a monotonic deadline. Leave the event for `Poll`. |
| `RequestRedraw(Owner)` | Combine repeated repaint requests. |
| `RequestClose(Owner)` | Request orderly shutdown. The window stays alive until its owner leaves scope. |
| `WakeToken(Owner)` and `Wake(Token)` | [Notify the owner](window/events.md#worker-notifications) after publishing work. |
| `Displays(Owner)` and `RequestMode(Owner, Request)` | [Select an output](window/display.md). Wait for the accepted request's final event. |

Set `Options.Desktop` to `Backend.Automatic`, `Win32`, `X11` or `Wayland`.
A forced selection returns `WindowError.Unavailable` if the required desktop is absent.
A title must contain no NUL. Each initial dimension must be between 1 and 32768.
Set `Options.MinWidth` and `Options.MinHeight` to `0` for no minimum, or to `1..32768` up to the initial size.
Set `Options.Fullscreen` to open directly in desktop fullscreen mode when supported.
Set `Options.CustomTitleBar` to remove the standard frame and handle caption hit tests on [Win32](window/windows.md).

`ClientWidth` and `ClientHeight` use logical units.
`Width` and `Height` give drawable pixels. They are zero during suspension.
`Dpi` uses 96 as the base scale, and `Scale` equals `Dpi / 96.0`.
Use `Revision` to detect a changed drawable before presentation.
Read `State` (`WindowState.Normal`, `Minimized`, `Maximized` or `Fullscreen`) and `Resizable` from `Snapshot`.
Check `Visible` separately from `Focused`.

Unsupported backend operations return `WindowError.Unsupported`.
Desktop transfer failures can report `WindowError.Timeout` or `WindowError.LimitExceeded`.

## Desktop services

| Operation | Contract |
| --- | --- |
| `Minimize(Owner)`, `Maximize(Owner)`, `Restore(Owner)` | Request a window state transition. Confirmed changes arrive as `Event.Kind.State`. |
| `SetPosition(Owner, X, Y)` | Move the window in desktop coordinates. Returns `WindowError.Unsupported` on [Wayland](window/wayland.md). |
| `SetSize(Owner, Width, Height)` | Resize the client area to `Width` × `Height` logical points. Each dimension must be between 1 and 32768. |
| `PlacementOf(Owner)` | Return saved `Placement` (`X`, `Y`, `Width`, `Height`, `State`, `Positioned`). `Positioned` is false when the compositor hides coordinates. |
| `BeginMove(Owner, Serial)` | Start an interactive window move with the pointer press `Serial` or timestamp. |
| `SetCursor(Owner, Shape)` | Set `Cursor` to `Arrow`, `Hand`, `Text`, `ResizeHorizontal`, `ResizeVertical`, `Move` or `NotAllowed`. |
| `SetTextInputRect(Owner, Area)` | Send `CaretRect` (`X`, `Y`, `Width`, `Height` in logical points) to the input method. `Width` and `Height` must be non-negative. |
| `SetDocument(Owner, Value)` | Supply the active editor text and selection. Pass `None` when editing ends. |
| `NativeHandle(Owner)` | Return `NativeDisplay` (`Kind` and borrowed `Handle`). `NativeDisplayKind` distinguishes `Win32`, `Xcb` and `Wayland`. |

`NativeHandle(Owner)` borrows the native `HWND`, `xcb_connection_t *` or `wl_display *` pointer.
The borrowed handle stays valid only while `Owner` remains open.

## Clipboard

| Operation | Contract |
| --- | --- |
| `Clipboard(Owner)` | Return the cached `ClipboardSnapshot` (`Generation`, `Status`, `Text`) without blocking. |
| `RequestClipboard(Owner)` | Start or reuse a text transfer and return its selection generation. |
| `SetClipboard(Owner, Text)` | Publish UTF-8 text without embedded NUL and update the owned snapshot. |

`ClipboardStatus` reports `Empty`, `Pending`, `Ready`, `TimedOut`, `TooLarge` or `Unavailable`.
`Text` is non-empty only when `Status` is `ClipboardStatus.Ready`.
Each selection or ownership change increments `Generation` and invalidates cached text.
Transfers advance outside frame callbacks during `Poll` and `Wait`. They enforce a 1000 ms timeout and a 4 MiB byte limit.
A clipboard call never pumps native events inside a widget callback.

## Software pixel presentation

| Operation | Contract |
| --- | --- |
| `WithSoftware(Owner, Body)` | Claim exclusive software presentation on `Owner` and pass a borrowed `SoftwarePresenter` to `Body`. Releases GDI, XCB or Wayland buffers on exit. |
| `PresentPixels(Surface, Pixels, Width, Height, Stride, Revision, Damage)` | Present premultiplied BGRA8888 `Pixels` at confirmed geometry `Revision`. Returns `PresentStatus.Presented`, `Deferred` or `Rebuild`. |
| `SoftwareRevision(Surface)` | Return the confirmed geometry revision of `Surface`, or zero if unavailable. |

`Damage` accepts `option of [DamageRect]` (`X`, `Y`, `Width`, `Height` in pixels) for partial blits.
`PresentPixels` returns `Rebuild` when `Revision` or dimensions differ from the current window geometry.
It returns `Deferred` while the window is hidden, transitioning or awaiting a Wayland buffer release.

## Synchronous hooks

| Operation | Contract |
| --- | --- |
| `SetCaptionHitTest(Owner, Callback)` | Install or clear `option of [CaptionHitTest]` (`function(X: float32; Y: float32): CaptionHit`). |
| `SetLiveRedraw(Owner, Callback)` | Install or clear `option of [LiveRedraw]` (`procedure(Width: int32; Height: int32; Dpi: int32)`). |

`CaptionHit` classifies logical client coordinates as `Client`, `Caption` or `Maximize`.
`LiveRedraw` receives drawable pixels and monitor DPI during interactive resize loops.
Both hooks run synchronously on the owner thread inside native callbacks.
A re-entrancy guard blocks nested hook calls and causes window operations invoked inside a hook to return `WindowError.Busy`.
Games can leave both hooks unset with `None`.

## Lifetime

Borrow the window only on its owner thread. `WrongThread` and `Closed` report invalid access.
Stop worker notifications before releasing the handle.
End the presentation scope before destroying the window. Leaving scope also releases a temporary display change.

See [window verification](window/testing.md) for portable tests and desktop probes.

## Source

- [Window options, state and errors](../../../../src/fpas/std/ui/window/model.fpas)
- [Clipboard state machine](../../../../src/fpas/std/ui/window/clipboard.fpas)
- [Synchronous hook storage and guards](../../../../src/fpas/std/ui/window/hooks.fpas)
- [Native callback storage](../../../../src/fpas/std/ui/window/storage.fpas)
- [Ownership and waiting](../../../../src/fpas/std/ui/window/host.fpas)
- [Public operations](../../../../src/fpas/std/ui/window.fpas)
