# Select a window renderer

The [SDK build](../../../program-structure/build/cui-build.md) selects the window backend.
The backend owns the window and handles input. The renderer draws the view.
For example, the SDL3 backend can draw with OpenGL or software.

## Choose a renderer

In the [first window](first-app.md) example, use
`Gui.Options(Title := 'Preview', Renderer := Gui.Renderer.OpenGl)` to require OpenGL.
Both `Gui.Run` and `Gui.RunWithSubscriptions` apply the choice when they create the window.

| `Gui.Renderer` value | Behavior |
| --- | --- |
| `Automatic` | Let CUI choose. This is the default. |
| `Software` | Draw with the CUI software rasterizer. |
| `OpenGl` | Require an OpenGL context. A CPU driver can provide one. |
| `Direct3D12` | Require the optional Direct3D 12 renderer on Win32. |
| `Vulkan` | Require the optional Vulkan renderer on X11 or Wayland. |

`Gui.HasRenderer(Choice)` checks the loaded SDK library. This check opens no window.
The driver and display must also support the requested renderer.
An explicit choice returns `Error(Gui.RunError.RendererUnavailable)` if the library omits it or CUI selects another renderer.
The host closes a mismatched window before starting the MVU session.
If the backend cannot create a window, the host returns `Error(Gui.RunError.WindowUnavailable)`.

## Automatic selection

By default, CUI tries OpenGL and can fall back to software.
On Win32, X11 and Wayland, it also prefers software when it detects a CPU OpenGL driver.
Set `CUI_RENDERER=opengl` to allow that driver or `CUI_RENDERER=software` to request the CUI rasterizer.
In a build with the platform GPU renderer, use `CUI_RENDERER=d3d12` or `CUI_RENDERER=vulkan` to request it.
CUI can fall back if that request fails. Clear the variable when selecting a renderer in code.
A conflicting environment setting can cause an explicit request to fail.

## Check the active renderer

In an [OnLayout callback](subscriptions.md#observe-a-layout), read `Frame.Backend` and `Frame.Renderer`.
The backend is `win32`, `x11`, `wayland`, `sdl2`, `sdl3` or `glfw`.
`Frame.Renderer` gives the actual engine. It never reports `Automatic`.
`Frame.Software` is true only for the CUI software rasterizer.

Use the [renderer probe](renderer-tests.md) to test a specific combination.
See [OpenGL fragment shaders](opengl.md) to draw an image with GLSL.

[Window host](../../../../../src/fpas/std/ui/gui.fpas) ·
[Renderer selection](../../../../../src/fpas/std/ui/gui/host/renderers.fpas) ·
[CUI renderer adapter](../../../../../src/bootstrap/gui/renderer.c) ·
[Frame observations](../../../../../src/fpas/std/ui/gui/host/live.fpas)
