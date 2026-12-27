# Select a window renderer

`Std.Ui.Window` owns the native window on Win32, X11, or Wayland and handles input.
The renderer draws the CUI view onto that window using FPAS Vulkan or the CUI software rasterizer.

## Choose a renderer

In the [first window](first-app.md) example, use
`Gui.Options(Title := 'Preview', Renderer := Gui.Renderer.Vulkan)` to require Vulkan.
Both `Gui.Run` and `Gui.RunWithSubscriptions` apply the choice through `Std.Ui.Gui.Host.Desktop` when they open the window.

| `Gui.Renderer` value | Behavior |
| --- | --- |
| `Automatic` | Prefer hardware Vulkan and fall back to software on the same window when Vulkan is unavailable or CPU-only. This is the default. |
| `Software` | Draw with the CUI software rasterizer without loading Vulkan. |
| `Vulkan` | Require Vulkan presentation on the desktop window. |

`Gui.HasRenderer(Choice)` returns `true` for `Automatic`, `Software`, and `Vulkan`. This check opens no window.
The driver and display must also support Vulkan for an explicit `Vulkan` request.
An explicit `Vulkan` choice returns `Error(Gui.RunError.RendererUnavailable)` if Vulkan initialization fails.
The host closes the window before returning the error.
If the backend cannot create a window, the host returns `Error(Gui.RunError.WindowUnavailable)`.

## Automatic selection

With `Gui.Renderer.Automatic`, `Std.Ui.Gui.Host.Desktop` attempts hardware Vulkan first.
If Vulkan is missing, fails to initialize, or exposes only a CPU adapter, the host switches the same open window to the CUI software rasterizer.
Software rendering uses `Std.Ui.Window.WithSoftware` and retains premultiplied BGRA buffers with incremental tile damage.
`Std.Test.Gui.RunWindow` maps `Automatic` to `Software` for reproducible tests.

## Check the active renderer

In an [OnLayout callback](subscriptions.md#observe-a-layout), read `Frame.Backend` and `Frame.Renderer`.
The backend is `win32`, `x11`, or `wayland`.
`Frame.Renderer` gives the actual engine (`Software` or `Vulkan`). It never reports `Automatic`.
`Frame.Software` is `true` only for the CUI software rasterizer.

Use the [renderer probe](renderer-tests.md) to test a specific combination.

[Window host](../../../../../src/fpas/std/ui/gui.fpas) ·
[Desktop renderer selector](../../../../../src/fpas/std/ui/gui/host/desktop.fpas) ·
[Software presenter](../../../../../src/fpas/std/ui/gui/host/software.fpas) ·
[Vulkan presenter](../../../../../src/fpas/std/ui/gui/host/vulkan.fpas) ·
[Session engine](../../../../../src/fpas/std/ui/gui/host/session.fpas) ·
[Rendering test](../../../../../tests/native/gui/host/rendering.fpas) ·
[Desktop probe](../../../../../tests/native/gui/rendering/desktop.fpas) ·
[Rendering runner](../../../../../tests/native/gui/rendering/main.fpas) ·
[Pixel checks](../../../../../tests/native/gui/rendering/pixels.fpas)
