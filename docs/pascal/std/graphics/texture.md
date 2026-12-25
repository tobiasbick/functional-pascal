# Draw a pixel art scene

Run the [texture example](../../../../examples/std/graphics/texture.fpas) with a [current SDK](../../program-structure/build/bootstrap.md).
Use an interactive desktop with a Vulkan driver.

```sh
bin/fpas run examples/std/graphics/texture.fpas
```

On Windows use `bin/fpas.exe`. To run outside the checkout, copy the example and run it with the installed compiler.
It needs no image files. The program generates the landscape, a checkerboard and a translucent marker in FPAS.

## Controls

| Input | Effect |
| --- | --- |
| Arrow keys | Move the camera by eight world pixels. |
| Mouse wheel | Change the zoom from 1 to 4. Keep the world pixel under the pointer when the camera limits permit it. |
| Pointer motion | Highlight the tile under the pointer. |
| Left click | Pin the selected tile. Click in the margin to clear the selection. |
| Right click | Clear the pinned tile. |
| Space | Reset the camera and selection. |
| Escape or window close | Exit the event loop. |

Watch the scale, zoom, camera and pinned tile in the title.
Resize the window below 640 × 360 to inspect the [center crop](coordinates.md).
The program uses [MVU](../ui/mvu.md) for state updates.
Its event loop keeps the last displayed transform for each pointer event.
It waits for events when the frame is current.

## Present one frame

```sh
bin/fpas run examples/std/graphics/texture.fpas -- --once
bin/fpas run examples/std/graphics/texture.fpas -- --wayland --once
bin/fpas run examples/std/graphics/texture.fpas -- --x11 --once
```

Use the last two commands only on Linux. Without a backend option, [window selection](../ui/window.md) is automatic.
`--once` prints the drawable size, transform, draw count and uploaded bytes after a successful presentation.
The 480 × 240 image and 16 × 16 marker occupy 461824 bytes of RGBA payload.
The initial frame needs one visible quad. A hover or selection can add a marker.

See the [drawing API](../graphics.md) and [verification procedure](testing.md).
