# Camera tracking and parallax

Use `Std.Game.Camera2D` to project world pixels into a [logical drawing grid](../graphics/coordinates.md).
The camera contains a world position and a zoom. A layer can follow a fraction of that position.
The camera has no clock or renderer.

## Follow an object

1. Read the previous and current positions from the [view callback](../game.md#start-a-session).
2. Choose a grid pixel for the target. For example, use the center of the playfield.
3. Call `Follow(Previous, Current, Fraction, Anchor, Zoom)`. Use a fraction from zero through one.
4. Assign the result to [`Scene.Eye`](scene2d.md). Use the same camera for all world layers.

`Follow` interpolates the target first. It then subtracts the anchor divided by the zoom.
Use `Camera(X := X, Y := Y, Zoom := Zoom)` to specify the world position of the grid origin directly.
A zoom from 1 through 64 sets the number of grid pixels per world pixel.

## Scroll each layer

`Eye.Layer(Factors)` returns a `Transform` or `None`.
Use `Scroll(X := Horizontal, Y := Vertical)` to set the factors. Both default to one.

| Horizontal factor | Effect of moving the camera 100 world pixels to the right at zoom 1 |
| --- | --- |
| 0 | Keep the horizontal origin fixed. The layer still uses world zoom. |
| 0.25 | Move the background 25 grid pixels to the left. |
| 1 | Move the playfield 100 grid pixels to the left. |
| 1.5 | Move a foreground layer 150 grid pixels to the left. |

The transform multiplies each camera coordinate by its factor and the zoom.
It rounds each result to the nearest integer, with ties to even.
It rejects invalid zoom values and offsets outside ±9,007,199,254,740,991.
`GridPoint(X, Y)` multiplies each world coordinate by the zoom and subtracts the rounded offset.
Adjacent edges share the same transform. Reversing motion restores the same positions without accumulating rounding errors.

Use `Scene.Hud` for objects that must ignore both movement and zoom.
Keep collision tests and simulation positions in world coordinates.

## Pick a point

Use the [displayed scene](scene2d.md#use-the-displayed-frame) to interpret window events.
For a custom loop, call `Transform.Pick(View, X, Y)` with the displayed neutral viewport and drawable coordinates.
The viewport removes the margins and integer display scale. The transform then adds the offset and divides by the zoom.
It rounds toward negative infinity. For example, an offset of −1 at zoom 2 maps grid column zero to world column −1.

The result is `None` in a margin, for an invalid transform or for a viewport with its own camera.
Use the playfield transform for world input. Use a parallax layer only when you want to address that layer.

[Camera source](../../../../src/fpas/std/game/camera2d.fpas) · [Layer example](scene2d.md#prepare-a-scene-without-a-window) · [Tests](testing.md)
