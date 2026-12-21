# Run the Vulkan window example

Use an interactive Windows or Linux desktop with a system Vulkan loader and a compatible driver.
From the repository root, run the [example](../../../../../examples/std/graphics/vulkan/window.fpas) with the current SDK.

```sh
bin/fpas run examples/std/graphics/vulkan/window.fpas
```

On Windows, use `bin\fpas.exe`.
With an installed SDK, copy the single source file to a directory of your choice and run `fpas run window.fpas`.
The program prints the device, queue families and presentation fence support.
The title and console show the desktop, pixel dimensions, window mode and effective presentation mode.

## Controls

| Input | Effect |
| --- | --- |
| Space or primary click | Alternate between opaque blue and yellow. A click also displays client pixel coordinates. |
| Alt+Enter | Enter borderless fullscreen on the current output or return to the window. |
| V | Switch between FIFO and immediate presentation when available. |
| Escape | Return to the window first. In a window, request close. |
| System close | Release presentation resources and the window. |

The example uses [MVU](../../ui/mvu.md) for value updates.
The application owns the [event loop](../../ui/window/events.md), drains bounded batches and draws on demand.
A static view needs no animation timer.

## Select a desktop

Pass options after `--`. Use `--once` for a single successful frame.
A five-second deadline limits the wait for that frame after setup.
On Linux, `--x11` and `--wayland` each require the specified protocol.

```sh
bin/fpas run examples/std/graphics/vulkan/window.fpas -- --once
bin/fpas run examples/std/graphics/vulkan/window.fpas -- --wayland --once
bin/fpas run examples/std/graphics/vulkan/window.fpas -- --x11 --once
```

## Test a temporary physical mode

Use a dedicated display for this operation. It changes the desktop resolution when supported.
Start in a window. Use Left and Right to select the output. Use Up and Down to select a mode.
Read the dimensions and refresh rate before you press Enter.
Only the first Enter after a selection requests the [physical change](../../ui/window/display.md).
After confirmation from the desktop, press Enter again within 15 seconds to keep the mode for the session.
If the deadline expires, the program requests restoration. Escape also restores the window.
A desktop without physical control reports that the operation is unavailable.

## Source

- [Portable MVU window example](../../../../../examples/std/graphics/vulkan/window.fpas)
