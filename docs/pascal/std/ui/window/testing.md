# Verify window behavior

Run these tests from the repository root with a [current SDK](../../../program-structure/build/bootstrap.md).
The portable tests check public contracts, including option limits (`MinWidth`, `MinHeight`), desktop types and display choices.
The native tests build the desktop programs and exercise queue, clipboard, hook and transition logic without opening a display.

```sh
bin/fpas test tests/fpas/std/ui/window-tests.fpasproj
bin/fpas test --filter Tests.Native.Window tests/native/native-tests.fpasproj
```

The [shared fixture](../../../../../tests/native/fixtures/stdunits.fpas) checks that the installed SDK rejects an import of a private unit.
It copies the standard library to a scratch directory and exposes test units only in the copy.
The [2D drawing checks](../../graphics/testing.md) use the same fixture for single source files and a test project.
The queue probe checks native layouts, event order, text filtering, [file URI decoding](events.md#owned-payloads-and-scale), payload ownership and receipt scale.
It also checks overflow cleanup, clipboard state transitions, hook re-entrancy guards and terminal mode events.
On Linux, it checks the [X11 mapping deadlines](x11.md) and a delayed XWayland notification after 4282 ms.

## Desktop probes

Use an interactive desktop for these programs. Run each with `bin/fpas run` and the path in the table.
None of them requires a Vulkan loader.
On Win32, the input probe finds its window by title and checks the process ID before it sends events.

| Program | Expected result |
| --- | --- |
| `tests/native/window/lifetime.fpas` | Open and release a small window three times. Check the initial geometry and active protocol. |
| `tests/native/window/events.fpas` | Check redraw merging, a deadline, wake before and during a wait, a title change and close. On Win32 also send keyboard and pointer messages to the test window. |
| `tests/native/window/modes.fpas` | List output capabilities. For a current fullscreen output, reject invalid and stale choices and a second pending request. Enter borderless mode and check the restored dimensions. |
| `tests/native/window/desktop.fpas` | Run with `--backend=win32\|x11\|wayland\|auto`. Exercise desktop services, window states, placement, cursors, native handle, clipboard, hooks and explicit `Unsupported` replies on the selected backend. |

A compositor can wait for the first image before reporting a current output.
Use the [presentation probe](../../graphics/vulkan/testing.md#desktop-probes) for a mapped Wayland window.
Reserve physical mode changes for a dedicated interactive display.

On Windows 11, the desktop probe reads the corner preference from the Desktop Window Manager.
It checks the system default for standard windows and rounded corners for custom title bars.

## Source

- [Open and release](../../../../../tests/native/window/lifetime.fpas)
- [Worker and input checks](../../../../../tests/native/window/events.fpas)
- [Display checks](../../../../../tests/native/window/modes.fpas)
- [Desktop service probe](../../../../../tests/native/window/desktop.fpas)
- [Portable contracts](../../../../../tests/fpas/std/ui/window/contracts.fpas)
- [Event, clipboard, hook and transition probe](../../../../../tests/native/window/queue.fpas)
- [Window tests and desktop program builds](../../../../../tests/native/window/contracts.fpas)
