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
end;

end program;

```

Use `case` or `try` for recoverable errors in an application.
The example uses `Unwrap` to stop on setup or connection failure.

## Configure and inspect

| Operation | Contract |
| --- | --- |
| `Open(Options)` | Bind the returned `Handle` with `using const`. The defaults request a 960 × 540 client with the title `FPAS`. |
| `Inspect(Owner)` | Read the backend, fallback reason, window ID, geometry, DPI, visibility, focus, mode, topology and transition state. |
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

`ClientWidth` and `ClientHeight` use logical units.
`Width` and `Height` give drawable pixels. They are zero during suspension.
`Dpi` uses 96 as the base scale. Use `Revision` to detect a changed drawable before presentation.
Check `Visible` separately from `Focused`.

## Lifetime

Borrow the window only on its owner thread. `WrongThread` and `Closed` report invalid access.
Stop worker notifications before releasing the handle.
End the presentation scope before destroying the window. Leaving scope also releases a temporary display change.

See [window verification](window/testing.md) for portable tests and desktop probes.

## Source

- [Window options, state and errors](../../../../src/fpas/std/ui/window/model.fpas)
- [Native callback storage](../../../../src/fpas/std/ui/window/storage.fpas)
- [Ownership and waiting](../../../../src/fpas/std/ui/window/host.fpas)
- [Public operations](../../../../src/fpas/std/ui/window.fpas)
