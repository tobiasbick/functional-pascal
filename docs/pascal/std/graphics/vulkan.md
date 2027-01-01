# `Std.Graphics.Vulkan`

Present a solid color in a [native window](../ui/window.md).
The program supplies the event loop. The presenter owns the Vulkan instance, surface, device and swapchain.
Start with the [runnable example](vulkan/example.md).
For textured rectangles, use [`Std.Graphics`](../graphics.md) on the same kind of window.

## Open a presentation scope

1. Import `Std.Ui.Window as Window` and `Std.Graphics.Vulkan as Vulkan`.
2. Open one window and bind its handle with `using const`.
3. Call `Vulkan.WithPresentation(Owner, Vulkan.Options(), Run)` on the window thread.
4. In `Run`, handle input and call `PresentClear` when the view changes.
5. Return the result from `Run` to release the presenter. Release the window last.

`Run` receives a `Window.Handle` and a `Vulkan.Presenter`.
It returns `result of [boolean, Vulkan.VulkanError]`. The application defines the meaning of the boolean.
`WithPresentation` returns that result or a [setup error](vulkan/setup.md).
Both arguments are borrows. Keep all presenter calls on the window thread inside this scope.
A nested presentation on the same window returns `PresenterInUse`.

## Draw one frame

Use `Window.Inspect(Owner)` to read `Visible`, `Transitioning` and `Revision`.
Pass the confirmed revision to `Vulkan.PresentClear(View, Revision, Color)`.
`Vulkan.Color(Blue := 1.0)` selects opaque blue.
Each linear `float32` component must be finite and in the range 0 to 1.
Alpha defaults to 1. Invalid input returns `InvalidColor` before submission.

| `Frame` | Action |
| --- | --- |
| `Presented` | Clear the redraw flag. Wait for the next input or redraw. |
| `Deferred` | Keep the redraw flag. Wait for a drawable size or set a short retry deadline for a busy device. |
| `Rebuild` | Read the latest geometry and retry after processing pending events. |

Avoid scheduled retries while the window is hidden or a display transition is pending.
`Presented` means that the driver accepted the presentation. Check the [displayed color](vulkan/testing.md) separately.
Return a terminal device or surface error from the callback. See [submission and recovery](vulkan/submission.md).

## Inspect and change presentation

`Vulkan.Inspect(View)` returns the active desktop, device name and type, device API version,
queue families, image format, pixel dimensions, image count and presentation settings.
`Generation` counts completed swapchain builds. `Presented` and `Suboptimal` count accepted results separately.

The default `Options.VSync` selects FIFO.
`RequestVSync(View, false)` requests immediate presentation. It can allow tearing.
Check `Info.ImmediateAvailable` or handle `Unsupported`.
A false success value means the request must wait for a drawable window or an acquired image.
Retry it explicitly. Read `Info.VSync` after success to report the effective [swapchain mode](vulkan/swapchain.md).

## Present a UI draw list

Use `Vulkan.WithUiPresentation(Owner, Settings, Body)` to claim Vulkan presentation together with a scoped `UiLayer`.
Manage UI textures with `UiCreateTexture`, `UiUpdateTexture`, `UiDestroyTexture` and `UiSetHoldDeferred`.
Call `PresentUi(Layer, Revision, List)` to clear to the UI background and draw indexed `UiVertex` and `UiCommand` batches in one pass.
Keep each borrowed buffer valid for its declared count until the call returns.
Each draw range must fit the index buffer. Each index must select an existing vertex.
The renderer rejects invalid geometry before it acquires a frame.
Call `RenderUiOffscreen(Layer, List, Format)` to render into an offscreen RGBA8 UNORM (`37`) or sRGB (`43`) target and read back RGBA8 pixels.
The target dimensions must fit the device and the 256 MiB readback budget.
Call `UiSurfaceRevision(Layer)` to read the confirmed window revision inside live-resize hooks.

## Source

- [Options, frame status, colors, device information and errors](../../../../src/fpas/std/graphics/vulkan/model.fpas)
- [UI draw list, vertex, command and sRGB helpers](../../../../src/fpas/std/graphics/vulkan/ui/model.fpas)
- [UI SPIR-V shaders](../../../../src/fpas/std/graphics/vulkan/ui/shaders.fpas)
- [UI Vulkan texture table and descriptors](../../../../src/fpas/std/graphics/vulkan/ui/textures.fpas)
- [UI Vulkan pipeline and offscreen readback](../../../../src/fpas/std/graphics/vulkan/ui/pipeline.fpas)
- [Shared Vulkan C struct definitions](../../../../src/fpas/std/graphics/vulkan/abi.fpas)
- [Scoped presenter and public operations](../../../../src/fpas/std/graphics/vulkan.fpas)
