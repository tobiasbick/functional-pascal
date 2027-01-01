# `Std.Graphics`

Draw 2D textures in a [native window](ui/window.md). Use one FPAS API on Win32, X11 and Wayland.
Start with the [pixel art example](graphics/texture.md) for generated pixels.
Use [Sunset Harbor](graphics/harbor.md) for ordered sprites from a [PNG atlas](graphics/png.md).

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
It returns `result of [boolean, G.GraphicsError]`. The application defines the meaning of the boolean.
`WithRenderer` returns that result or an error from setup.
One window can have one renderer or one [Vulkan presenter](graphics/vulkan.md) at a time.
Keep all renderer calls on the owner thread within `Run`.

| `Options` field | Default | Accepted values |
| --- | --- | --- |
| `Size` | `Grid()` | 1 to 16384 pixels per axis. The default grid has 640 columns and 360 rows. |
| `Scale` | `ScaleMode.Fit` | Use `Fit` for integer scaling or `Cover` for fractional scaling and cropping. |
| `VSync` | `true` | Use FIFO. Set `false` to require immediate presentation. |
| `MaxTextures` | 64 | 1 to 128 live IDs |
| `MaxBytes` | 67108864 | 4 to 268435456 bytes of RGBA payload |
| `MaxCommands` | 4096 | Positive `uint32` count of quads per frame, including clipped quads |
| `BatchSize` | 16384 | Positive `uint32` count of visible sprites per draw. Use 1 for the reference path. |

`Options.IsValid()` checks the limits. The byte limit excludes row padding, staging memory and driver allocation overhead.
Device limits can be lower.

## Supply pixels

Supply bytes directly or call [`Png.Decode`](graphics/png.md#decode-an-image) or [`Jpeg.Decode`](graphics/jpeg.md#decode-an-image).
Choose a filter when you upload the image. Both calls return a `G.Texture` or a graphics error.

- Use `G.Upload(Renderer, Image)` for pixel art. It selects `G.Filter.Nearest`.
- Use `G.UploadWithFilter(Renderer, Image, G.Filter.Linear)` to interpolate neighboring texels.
  Use this filter for a [TrueType atlas](graphics/truetype.md#draw-a-page).

The filter applies to the whole texture for its lifetime. It controls both magnification and minification.
To use both filters on the same color image, upload it twice. Each upload needs a slot and its own byte budget.
The [samplers](graphics/vulkan/textures.md) clamp at the image boundary. Leave padding between atlas entries for linear filtering.

The rectangular `Image` starts at the top left. Each pixel has four `uint8` values in red, green, blue, alpha order.
For `Image.Shader = G.Shader.Sprite` (the default), supply straight alpha.
Set `Space` to `Encoding.Srgb` (the default) or `Encoding.Linear`. Alpha is always linear.

Set `Image.Levels` to request mipmaps for a sprite with linear filtering. Supply pixels for the first level only.
Each dimension halves at each level, down to one pixel. `Image.TextureBytes()` includes the generated levels.
Use `Image.Supports(Filter)` to check the image and filter together.

For a [signed distance field](graphics/truetype.md#scale-text-with-a-distance-field), set `Image.Shader` to `G.Shader.Sdf`.
Store the distance in alpha. Use `G.Encoding.Linear` and `G.Filter.Linear`.
`Image.Supports(Filter)` checks the image and filter together. An incompatible upload returns `InvalidImage` before allocation.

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

To draw a textured mesh beneath the sprites, pass `Triangles` in drawing order.
Give each triangle a live color texture and three vertices with position, normalized texture coordinates and tint.
The [mesh buffer](graphics/vulkan/batches.md#triangle-lists) grows with demand independently of the sprite budget.
By default the mesh uses the tinted texture. Set `Vertex.Sheen` between zero and one to brighten light texels.
Set `Vertex.Surface` to a `G.Material` with positive `Roughness` to enable [microfacet lighting](graphics/vulkan/shaders.md#triangle-pipelines).
Use values from zero to one for `Roughness`, `Metallic` and `Relief`. The shader clamps positive roughness to at least 0.08.
On lit water, use positive `Sheen` and supply the wave phases `WaveX` and `WaveY` in radians.
To trace [reflected rays](graphics/vulkan/shaders.md#water-reflections), draw the receiver again with the target texture and a `G.Reflection` at each vertex.
The frame's vertex count must fit in `uint32`. Each triangle uses three vertices.

Each `Quad` describes one sprite. Supply the following values.

| Field | Meaning |
| --- | --- |
| `Texture` | A live upload in this renderer. An atlas uses one texture for many source rectangles. |
| `Shader` | Match the image's `G.Shader.Sprite` or `G.Shader.Sdf`. The latter uses the tint as the text color and reconstructs opacity from alpha. |
| `Source` | Positive rectangle in texels, fully inside the upload. |
| `Destination` | World position of the pivot and size in world pixels. Each span must be 1 through 16384. |
| `Pivot` | Offset from the top left in destination pixels. Each component ranges from zero to the corresponding span, inclusive. The default is (0, 0). |
| `Tint` | Straight linear RGBA multipliers from 0 to 1. The default is opaque white. |
| `FlipX`, `FlipY` | Reverse sampling inside the source on the specified axis. Both default to false. |
| `Clip` | Optional rectangle in grid pixels. A zero span hides the sprite. A negative span is invalid. |
| `Blend` | `G.Blend.Over` by default. `G.Blend.Additive` adds the source contribution to the destination RGB. Both use source-over alpha. |

For a 16 × 32 sprite anchored at its feet, set `Pivot` to `G.Point(X := 8, Y := 32)`.
A destination position of (40, 50) places the top left at (32, 18).
`Quad.Bounds()` returns the world rectangle or `None` for a bad pivot, nonpositive span or origin outside `int32`.
The [game scene](game/scene2d.md#place-and-order-sprites) uses the same bounds before it culls sprites and expands repeating layers.
Pass the rectangle to [`Project`](graphics/coordinates.md) for a visibility test. A pivot outside the view can still have visible pixels.

The renderer checks every command before acquisition, including hidden sprites.
It rejects a shader mismatch or a distance texture on a triangle with `InvalidFrame`.
It [groups adjacent visible sprites](graphics/vulkan/batches.md) with the same texture, shader and blend mode.
Changing source, clip, position, tint or orientation keeps a group intact.
The renderer preserves order during [sampling and blending](graphics/vulkan/shaders.md).

`G.Draw(Renderer, Frame)` returns a `Report` or a graphics error.

| `Report.Status` | Action |
| --- | --- |
| `Presented` | Save `Report.View` for pointer events. Clear the redraw flag. |
| `Deferred` | Keep the last view. Wait for a drawable size or retry a busy device with a short deadline. |
| `Rebuild` | Keep the last view. Process events, inspect the window and try the current revision. |

Only `Presented` supplies a view. A submitted frame can consume uploads even when the status is `Rebuild`.

| Report field | Measurement |
| --- | --- |
| `Sprites` | Visible instances in this submission |
| `DrawCalls` | Mesh and sprite drawing commands after clipping and batching |
| `UploadedBytes` | New RGBA payload since the previous submission. A skipped attempt reports zero. |
| `GeometryBytes` | 108 bytes per triangle and 80 bytes per visible sprite. This excludes the fixed indices. |
| `BufferBytes` | Device allocations for the mesh and sprite buffers, including driver padding |
| `WaitNanoseconds` | Elapsed time in acquisition, fence waits and queue presentation during this attempt. Includes time on deferred attempts. |

See the [sprite benchmark](graphics/benchmark.md) for measurement boundaries.

## Share the pass with a GUI overlay

Use `G.OverlayLayer(Renderer)` to borrow a `Vulkan.UiLayer` on the same Vulkan device and swapchain pass.
Call `G.DrawWithOverlay(Renderer, Frame, Overlay)` to draw scene meshes, quads and an optional `Vulkan.UiDrawList` in one render pass and one presentation.
When `Overlay` is `None`, the renderer allocates no UI textures or pipelines.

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
