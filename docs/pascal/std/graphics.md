# `Std.Graphics`

Draw 2D textures in a [native window](ui/window.md). Use one FPAS API on Win32, X11 and Wayland.
Start with the [pixel art example](graphics/texture.md). It generates all pixels in memory.

Use [Fit, Project and Pick](graphics/coordinates.md) without a window or graphics driver.
A renderer needs the [system Vulkan loader and a graphics driver](graphics/vulkan/setup.md).
It does not need an external shader compiler.

## Open a renderer

1. Import `Std.Ui.Window as Window` and `Std.Graphics as G`.
2. Open a window with `Window.Open`. Bind the handle with `using const`.
3. Call `G.WithRenderer(Owner, G.Options(), Run)` on the window thread.
4. In `Run`, upload the textures and process events in the application loop.
5. Return from `Run` to release all textures and the renderer. Release the window last.

`Run` receives a borrowed `Window.Handle` and `G.Renderer`.
It returns `result of (boolean, G.GraphicsError)`. The application defines the meaning of the boolean.
`WithRenderer` returns that result or an error from setup.
One window can have one renderer or one [Vulkan presenter](graphics/vulkan.md) at a time.
Keep all renderer calls on the owner thread within `Run`.

| `Options` field | Default | Accepted values |
| --- | --- | --- |
| `Size` | `Grid()` | 1 to 16384 pixels per axis. The default grid has 640 columns and 360 rows. |
| `VSync` | `true` | Use FIFO. Set `false` to require immediate presentation. |
| `MaxTextures` | 64 | 1 to 128 live IDs |
| `MaxBytes` | 67108864 | 4 to 268435456 bytes of RGBA payload |
| `MaxCommands` | 4096 | 1 to 16384 quads per frame, including clipped quads |

`Options.IsValid()` checks the limits. The byte limit excludes row padding, staging memory and driver allocation overhead.
Device limits can be lower.

## Supply pixels

Call `G.Upload(Renderer, Image)`. It returns a `G.Texture` or a graphics error.
The rectangular `Image` starts at the top left. Each pixel has four `uint8` values in red, green, blue, alpha order.
Supply straight alpha. Set `Space` to `Encoding.Srgb` (the default) or `Encoding.Linear`. Alpha is always linear.

- Set `Width` and `Height` to 1 through 16384 texels.
- Set `Stride` to zero for contiguous rows or to the byte distance between row starts.
  `Image.RowBytes()` returns the effective stride. It must be at least `4 * Width`.
- Supply at least `(Height - 1) * RowBytes() + 4 * Width` bytes in `Pixels`.
  The last row needs no trailing padding. `Image.IsValid()` checks these requirements.

Upload completes before the call returns. Reuse the ID across frames and [swapchain replacements](graphics/vulkan/swapchain.md).
Call `G.ReleaseTexture(Renderer, Key)` to invalidate the ID immediately. It returns true on success.
The renderer [retains storage](graphics/vulkan/textures.md) until the GPU finishes its work.
The renderer releases any remaining textures at scope exit.

## Draw a frame

Read `Window.Inspect(Owner)`. Wait while the window is hidden or a mode change is pending.
Pass the confirmed `Revision` to `G.Frame`. Set `Camera` and supply `Quads` in drawing order.
The optional `Clear` color covers the entire drawable, including margins. It defaults to opaque black.
Supply straight linear `float32` components from 0 to 1.

Each `Quad` takes a live `Texture`, a `Source` in texels and a `Destination` in world pixels.
The positive source rectangle must fit the upload. Each destination span must be 1 through 16384 pixels.
An optional `Clip` limits drawing in grid pixels. A zero span hides the quad. Negative clip spans are invalid.
Drawing uses [nearest sampling and source-over blending](graphics/vulkan/shaders.md).
All commands pass validation before the renderer acquires an image.

`G.Draw(Renderer, Frame)` returns a `Report` or a graphics error.

| `Report.Status` | Action |
| --- | --- |
| `Presented` | Save `Report.View` for pointer events. Clear the redraw flag. |
| `Deferred` | Keep the last view. Wait for a drawable size or retry a busy device with a short deadline. |
| `Rebuild` | Keep the last view. Process events, inspect the window and try the current revision. |

Only `Presented` supplies a view. `DrawCalls` counts one GPU draw per visible quad.
`UploadedBytes` counts new RGBA payload since the previous frame submission.
A skipped attempt reports zero. Even a frame that needs a rebuild after submission can consume uploads.

## Handle failures

| `GraphicsError` | Action |
| --- | --- |
| `InvalidOptions`, `InvalidImage` or `InvalidFrame` | Check dimensions, lengths, color ranges, zoom and rectangles. |
| `BudgetExceeded` | Read the resource name. Release textures, submit fewer commands or choose larger limits at setup. |
| `ForeignTexture` | Use a texture from this renderer. Each call to `WithRenderer` starts a new session. |
| `StaleTexture` | Discard the released ID even if a new upload uses the same slot. |
| `WindowFailed` | Inspect the [window error](ui/window.md). |
| `Backend` | Inspect the [Vulkan error](graphics/vulkan/setup.md). End the scope on a draw failure or device loss. |

Keep source pixels or a recipe for a new upload. After a surface or device failure, start a new renderer with a usable window.
See [graphics checks](graphics/testing.md) for examples of failures and recovery.

## Source

- [Public API and scoped renderer](../../../src/fpas/std/graphics.fpas)
- [Frames, images, IDs, options and errors](../../../src/fpas/std/graphics/model.fpas)
