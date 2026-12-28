# Pixel coordinates

Use one [`Std.Graphics`](../graphics.md) transform for drawing and pointer input.
The origin is at the top left. X increases to the right. Y increases downwards.
A `Rect` includes the left and top edges. It excludes the right and bottom edges.
Two adjacent rectangles share an edge without sharing any pixels.

## Fit a grid

Call `G.Fit(Size, Width, Height, Eye)` with the drawable width and height in pixels.
Use the dimensions from [`Window.Inspect`](../ui/window.md). Do not apply a second DPI correction.
`Fit` returns `None` for a suspended drawable, an invalid grid or an invalid camera.
The largest supported drawable has 32768 pixels per axis.
A `Grid` supports 1 to 16384 pixels per axis. The default is 640 × 360.

The viewport uses the largest integer `Scale` that fits both axes, with a minimum of 1.
Center each axis separately. Leave extra drawable pixels as margins.
If an axis is too short, crop the grid on that axis.
For an odd difference, the extra pixel goes on the right or at the bottom.

| Drawable | Scale | `Area` in drawable pixels | `Crop` in grid pixels |
| --- | --- | --- | --- |
| 1920 × 1080 | 3 | (0, 0), 1920 × 1080 | (0, 0), 640 × 360 |
| 1366 × 768 | 2 | (43, 24), 1280 × 720 | (0, 0), 640 × 360 |
| 1367 × 769 | 2 | (43, 24), 1280 × 720 | (0, 0), 640 × 360 |
| 317 × 501 | 1 | (0, 70), 317 × 360 | (161, 0), 317 × 360 |

`OriginX()` and `OriginY()` return the drawable position of grid pixel (0, 0).
For the last row, the origin is (−161, 70).
Use a smaller grid explicitly to show a wider part of that grid on a small display.
Use a viewport from `Fit`, `Cover` or a successful draw. `Viewport.IsValid()` checks the transform bounds.

## Fill a drawable with `Cover`

Call `G.Cover(Size, Width, Height, Eye)` or set `Graphics.Options.Scale := G.ScaleMode.Cover`.
`Cover` picks the larger horizontal or vertical ratio so the grid fills the entire drawable without margins.
Excess edges crop symmetrically around the center.
`Area` matches `(0, 0, Width, Height)`, while `ScaleX`, `ScaleY`, `CropOriginX` and `CropOriginY` hold exact fractional values.

| Drawable (1280 × 720 grid) | `ScaleX` / `ScaleY` | `Area` in drawable pixels | `CropOrigin` |
| --- | --- | --- | --- |
| 1280 × 720 | 1.0 | (0, 0), 1280 × 720 | (0.0, 0.0) |
| 1920 × 1032 | 1.5 | (0, 0), 1920 × 1032 | (0.0, 16.0) |
| 2560 × 1080 | 2.0 | (0, 0), 2560 × 1080 | (0.0, 90.0) |

`View.Pick` and `G.Project` honor `View.Mode` automatically.
The Vulkan renderer uses a separate float-scaled fragment pipeline for `Cover` while keeping `Fit` strictly integer.

## Project a rectangle

`Camera.X` and `Camera.Y` specify the world pixel at the grid origin.
`Camera.Zoom` gives the number of grid pixels along each side of a world pixel. It ranges from 1 to 64.
World positions can be negative.

1. Subtract the camera origin from each world edge. Multiply by the zoom.
2. Intersect the grid rectangle with `Crop` and the optional grid-space `Clip`.
3. Scale the visible edges by `Scale` and add the drawable origin.

`G.Project(View, World, Clip)` returns the visible drawable rectangle or `None`.
Pass `None` for the clip to use the whole visible grid.
Edges use integer arithmetic. The renderer [samples](vulkan/shaders.md) the complete destination rectangle even when only part is visible.

## Select a world pixel

Save `Report.View` only when `G.Draw` returns `Presented`.
For [pointer events](../ui/window/events.md), call `View.Pick(Item.X, Item.Y)` on that saved viewport.
It returns `None` outside `Area`. Inside the image it returns a world `Point`.
The 64-bit result can span the last pixel of a camera near the 32-bit coordinate limit.

If input waits in an application queue, keep the displayed transform with the event.
A resize or camera update can change the next transform before the application handles the click.
For the 1366 × 768 example and the default camera, (43, 24) selects (0, 0).
The adjacent point (42, 24) has no hit. The last visible point (1322, 743) selects (639, 359).

## Source

- [Integer transforms and half-open rectangles](../../../../src/fpas/std/graphics/geometry.fpas)
- [Viewport benchmark](../../../../benchmarks/std/graphics/viewport.fpas)
- [Viewport benchmark manifest](../../../../benchmarks/std/graphics/viewport.fpasproj)
- [Coordinate checks](testing.md)
