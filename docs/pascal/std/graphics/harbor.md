# Sunset Harbor

Run the [sprite example](../../../../examples/std/graphics/png/harbor.fpas) with its
[PNG atlas](../../../../examples/std/graphics/png/harbor.png).
Use a desktop with the [Vulkan system loader and a graphics driver](vulkan/setup.md).

## Run the example

From the repository root, pass the path to the atlas after `--`.
On Windows use `bin/fpas.exe`.

```sh
bin/fpas run examples/std/graphics/png/harbor.fpas -- examples/std/graphics/png/harbor.png
```

With an installed SDK, copy `harbor.fpas` and `harbor.png` into one directory.
Run the following command there with `fpas` on the search path.

```sh
fpas run harbor.fpas -- --once
```

The program reads `harbor.png` from the working directory unless you supply a path.
`--once` prints the first presentation counts and exits. On Linux, add `--wayland` or `--x11` to select the desktop.
The window title shows the visible sprite count and the number of GPU draws.

| Key | Action |
| --- | --- |
| Left or Right | Move the boat. Reverse its horizontal orientation and that of its reflection. |
| Space | Toggle the additive light around the beacon. |
| Escape | Close the window. |

## Read the frame

[Decode](png.md) the 256 × 180 RGBA8 atlas and upload its 184320 bytes once.
The [MVU](../ui/mvu.md) model stores the boat position, direction and light state.
The host owns the texture. It waits for events when the frame is current.

The picture uses a 320 × 180 grid. Each sprite has an anchor at the center of the bottom edge.
The [renderer](../graphics.md#draw-a-frame) preserves this order. The first three steps share a draw because each sprite carries its own clip.

1. Draw the sky, distant islands and birds.
2. Clip the water details to the sea. Flip the boat vertically for its reflection and reduce the opacity.
3. Remove the clip. Draw the isometric tiles in diagonal order and place the foreground objects.
4. Change to additive blending for the light and spark.

At the initial position, the full grid shows 503 visible sprites in two draws.
Switching off the light removes two sprites and one draw.
A smaller drawable can [crop the grid](coordinates.md) and reduce the counts.
