# Test desktop renderer selection

The [renderer probe](../../../../../tests/native/gui/rendererprobe.fpas) calls `Gui.RunWithSubscriptions` on the main thread.
It checks the first [layout observation](subscriptions.md#observe-a-layout) and closes the window on the second timer tick.
Use it to check the [renderer](renderers.md) and window backend that a desktop application receives.
The [controlled window tests](testing.md#step-through-a-window) use software by default.

## Run a live check

Use the SDK that you want to test. Run these commands from the repository root with a display available.
Clear `CUI_RENDERER` and `CUI_SCREENSHOT` before the run.

On Windows, check OpenGL with Win32.

```powershell
.\bin\fpas.exe run --timeout-ms 30000 tests/native/gui/rendererprobe.fpas -- opengl win32
```

On Linux, check the software renderer with X11.

```sh
bin/fpas run --timeout-ms 30000 tests/native/gui/rendererprobe.fpas -- software x11
```

The first argument selects `auto`, `software`, `opengl`, `d3d12` or `vulkan`.
The optional second argument checks the backend that the SDK supplies.
Omit it to accept any named backend.

The probe prints the active backend and renderer, for example `backend=win32 renderer=opengl`.
An explicit request must match the observed renderer. With `auto`, any concrete renderer can pass.
OpenGL can use a CPU driver. A successful OpenGL check does not establish hardware acceleration.

For an OpenGL window, the probe runs a [fragment shader](opengl.md) in the active context.
It checks the four RGBA bytes of one magenta pixel.
For other renderers, the shader call must return `Unavailable`.

| Exit code | Meaning |
| --- | --- |
| 0 | The window opened, the first layout passed the checks and the session closed. |
| 2 | The argument count or renderer name is invalid. |
| 3 | The host returned `RendererUnavailable` before reporting a layout. |

Other failures include a missing display, a backend mismatch or an absent first layout.

## Run the native test

The [native test](../../../../../tests/native/gui/host/renderers.fpas) builds the probe and loads the SDK's CUI library.
It checks that Windows rejects Vulkan and Linux rejects Direct3D 12 before window creation.
This check needs no display.

```sh
bin/fpas test --filter ChecksDesktopRendererSelection tests/native/native-tests.fpasproj
```

Set `FPAS_TEST_GUI_RENDERER` to add a live check to this test.
Optionally set `FPAS_TEST_GUI_BACKEND` to check the backend in the same run.
The test clears the CUI renderer and screenshot overrides. Each probe has a 30-second limit.
With `FPAS_TEST_GUI_RENDERER=opengl`, the test also checks [private contexts](opengl.md#choose-a-context) and shader errors.
It then forces software rendering to check the error for an unavailable context.
