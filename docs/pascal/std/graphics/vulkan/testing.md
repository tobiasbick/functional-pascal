# Verify presentation

Run the following checks from the repository root with a [current SDK](../../../program-structure/bootstrap.md).
The portable tests check the public options and color range.
The native fixture builds the example and probe without opening a display.

```sh
bin/fpas test tests/fpas/std/graphics-tests.fpasproj
bin/fpas test --filter Tests.Native.Graphics tests/native/native-tests.fpasproj
```

The [native fixture](../../ui/window/testing.md) exposes private test imports only in a scratch copy.
The setup probe checks missing surface extensions, absent devices, a missing swapchain extension and an unsuitable queue.
The fault probe uses FPAS callbacks for command lookup and driver results.
It checks queue selection, capability limits, partial setup, retirement, timeouts, out-of-date results,
suboptimal acquisition, surface loss and failed submission.
These checks require no installed Vulkan driver.

## Desktop probes

Use the installed SDK on an interactive desktop. Keep the center of the test window visible on Win32.
The Win32 probe finds its window by title and checks the process ID before it samples a pixel or resizes the window.

```sh
bin/fpas run tests/native/graphics/present.fpas
bin/fpas run tests/native/graphics/present.fpas -- --fullscreen
```

Read the device type, queue families, dimensions, format, image count and presentation counters.
The probe submits two different colors, rejects a second presenter on the same window and checks the available presentation modes.
On Win32 it samples the visible center, resizes repeatedly, minimizes and restores the window.
The `--fullscreen` option also presents in borderless mode and then in a window.
It does not change the physical resolution. On Wayland it checks rejection of physical requests.
On X11 and Wayland it also closes the window during a pending change and checks both terminal events.

Use the [interactive example](example.md) to force a Linux backend and test individual controls.
See the [acceptance matrix](../../../../future/game/milestone-1/verification.md) for hardware coverage.

## Idle and resource measurements

The measurement program presents one frame and allows half a second for startup events.
It then waits for 60 seconds. Compare event wakes, redraw batches and presented frames.
The final timeout counts as a wait. A close event interrupts the measurement.

Copy the SDK standard library to `.temp-data/measure-std/`.
In the copy's `core.fpasproj` add `Std.Ui.Window.Host` and `Std.Ui.Window.Storage` to `exports`.
Also add `Std.Test.Gui.Desktop` on Windows or `Std.Ui.Window.X11.Properties` on Linux.
Keep the installed manifest unchanged.

On Windows, the cycle test uses a [private test desktop](../../ui/gui/testing.md#windows).
It counts process handles, USER objects, GDI objects, resident memory and private committed memory.
The idle test uses the interactive desktop.

```powershell
bin/fpas.exe build --std-root .temp-data/measure-std tests/native/graphics/measure.fpas .temp-data/measure.exe
.\.temp-data\measure.exe --cycles
.\.temp-data\measure.exe
```

On Linux, use a dedicated 24-bit TrueColor X server for the color check.

```sh
bin/fpas build --std-root .temp-data/measure-std tests/native/graphics/measure.fpas .temp-data/measure
.temp-data/measure --colors
.temp-data/measure --x11
.temp-data/measure --cycles
```

The default Linux idle probe requires Wayland. The `--x11` option requires X11.
The `--colors` option reads the center pixel of the test window after each presentation.
It expects blue followed by yellow.
The `--cycles` option repeats open, present, resize, suspend, restore and release 100 times on Win32 or X11.
Each cycle must report three presentations and three swapchain generations.
For a dedicated Xvfb server, use `-noreset` to keep the server active between clients.
Compare handle or descriptor counts and resident memory after warmup. Stable counts alone cannot exclude memory leaks.

## Source

- [Presentation and fullscreen probe](../../../../../tests/native/graphics/present.fpas)
- [Portable contracts](../../../../../tests/fpas/std/graphics/vulkan.fpas)
- [Native fixture and program builds](../../../../../tests/native/graphics/contracts.fpas)
- [Deterministic driver failures](../../../../../tests/native/graphics/faults.fpas)
- [Instance and device setup checks](../../../../../tests/native/graphics/setup.fpas)
- [Idle and lifecycle measurement](../../../../../tests/native/graphics/measure.fpas)
