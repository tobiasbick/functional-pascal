# Linux windows

[`Window.Open`](../window.md) selects the protocol once on Linux and FreeBSD.
The application can run the same event loop on both desktops.

| `Options.Desktop` | Selection |
| --- | --- |
| `Automatic` | Try [Wayland](wayland.md). Release a partial connection before trying [X11](x11.md). |
| `Wayland` | Require the Wayland client, the compositor and xdg-shell. |
| `X11` | Require an XCB connection to the selected X server. This includes XWayland. |

Read `Snapshot.Desktop` for the active protocol.
`Snapshot.Fallback` contains the first `WindowError` if automatic selection had to retry.
A forced selection never switches to a different protocol.
Failure to create a [Vulkan surface](../../graphics/vulkan/setup.md) does not change the window backend.

The adapters call the desktop client libraries installed on the system.
FPAS supplies the bindings, the callback state and the event loop.

## Waiting

The owner creates a nonblocking `eventfd` with close-on-exec (`EFD_CLOEXEC | EFD_NONBLOCK`).
FreeBSD links `libthr.so.3` for `pthread_self`.
A producer writes to the descriptor with [`Window.Wake`](events.md#worker-notifications).
The owner polls the desktop connection and the wake descriptor in one call.
The Wayland path also requests write readiness if a flush would block.
An interrupted wait returns control to the deadline calculation.
The owner drains the counter before it delivers a wake event.
A callback cannot retain a pointer to the event consumer.

Before closing the connection, stop producers and release presentation resources.
The owner then releases the desktop and closes the signal descriptor.

## Source

- [Wake descriptor and poll](../../../../../src/fpas/std/ui/window/linux/signals.fpas)
- [Protocol selection and lifetime](../../../../../src/fpas/std/ui/window/linux/desktop.fpas)
- [Input, waits and window title](../../../../../src/fpas/std/ui/window/linux/pump.fpas)
- [Display operations](../../../../../src/fpas/std/ui/window/linux/modes.fpas)
