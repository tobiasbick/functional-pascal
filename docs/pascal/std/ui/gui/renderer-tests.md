# Test desktop renderer selection

The [renderer probe](../../../../../tests/native/gui/rendererprobe.fpas) calls `Gui.RunWithSubscriptions` on the main thread.
It checks the first [layout observation](subscriptions.md#observe-a-layout) and closes the window on the second timer tick.
Use it to check the [renderer](renderers.md) and window backend that a desktop application receives.
The [controlled window tests](testing.md#step-through-a-window) use software by default.

## Run a live check

Use the SDK that you want to test. Run these commands from the repository root with a display available.
Clear `CUI_RENDERER` and `CUI_SCREENSHOT` before the run.

On Windows, check Vulkan with Win32.

```powershell
.\bin\fpas.exe run --timeout-ms 30000 tests/native/gui/rendererprobe.fpas -- vulkan win32
```

On Linux, check the software renderer with X11.

```sh
bin/fpas run --timeout-ms 30000 tests/native/gui/rendererprobe.fpas -- software x11
```

The first argument selects `caps`, `auto`, `software`, or `vulkan`.
`caps` verifies `Gui.HasRenderer` for `Automatic`, `Software`, and `Vulkan` without opening a window, and prints `caps=ok`.
The optional second argument checks the backend that `Std.Ui.Window` supplies (`win32`, `x11`, or `wayland`).
Omit it to accept any named backend.

The probe prints the active backend and renderer, for example `backend=win32 renderer=vulkan`.
An explicit request must match the observed renderer. With `auto`, either `vulkan` or `software` can pass.

| Exit code | Meaning |
| --- | --- |
| 0 | The capability check passed, or the window opened, the first layout passed, and the session closed. |
| 2 | The argument count or renderer name is invalid. |
| 3 | The host returned `RendererUnavailable` before reporting a layout. |

Other failures include a missing display, a backend mismatch, or an absent first layout.

## Run the native test

The [native test](../../../../../tests/native/gui/host/renderers.fpas) builds the probe and copies the SDK's CUI library.
It runs `rendererprobe caps` with `DISPLAY`, `WAYLAND_DISPLAY`, and CUI overrides cleared to check capabilities without a display.

```sh
bin/fpas test --filter ChecksDesktopRendererSelection tests/native/native-tests.fpasproj
```

Set `FPAS_TEST_GUI_RENDERER` to add a live check (`auto`, `software`, or `vulkan`) to this test.
Optionally set `FPAS_TEST_GUI_BACKEND` to check the backend in the same run.
The test clears the CUI renderer and screenshot overrides. Each probe has a 30-second limit.

[Selection checks](../../../../../tests/native/gui/rendering/selection.fpas)
