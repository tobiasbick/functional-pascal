# Phase 3. Present desktop views and game overlays

Use the drawing commands from `cui_get_draw_data` after `cui_end_frame`.
The next `cui_begin_frame` invalidates the borrowed data. Copy any data that must outlive the frame.
Keep each presenter responsible for its own texture storage and synchronization.

## Report presentation to the host

Use the [displayed frame rules](contract.md#track-the-displayed-frame) for desktop windows, live resize and overlays.
Report the frame number, surface revision and outcome to FPAS.

- On success, publish the matching input geometry. Provide timing feedback for [frame scheduling](host.md#wait-without-polling).
- On deferral, keep the previous geometry. Retain the drawing data and textures until retry or cancellation.
  Notify the host when a buffer becomes available or return a retry deadline. Never run a private retry loop.
- On a surface change, discard obsolete drawing data and rebuild from the committed model without replaying actions.
- On failure, return the error to the host. Leave window teardown to FPAS.

## Desktop software rendering

Start with `cui_sw_create`, `cui_sw_iface` and `cui_sw_render`.
This path provides a reference image and lets a desktop application run without Vulkan.

1. Allocate a pixel buffer for the confirmed drawable size. Check stride, capacity and size arithmetic before each allocation.
2. Present through a Win32 bitmap, an X11 image transfer or a Wayland shared memory buffer.
   Match channel order and stride to the destination. Reuse a Wayland buffer only after release.
   If all buffers are busy, defer presentation and let the window loop process release events.
3. Keep the software thread option. Invalidate retained pixels on resize or scale change.
   Enable incremental rendering only when the buffer still contains its previous image.
4. Compare text, scrolling, clipping and translucent edges against the reference images.

The software renderer writes premultiplied pixels. [Sprite textures](../../pascal/std/graphics/vulkan/shaders.md) use straight alpha.
Avoid a full-window texture upload for each game frame.

## Vulkan rendering

Extend the [FPAS Vulkan recording path](../../../src/fpas/std/graphics/vulkan/drawing.fpas).
The CUI GPU renderer owns presentation. Calling it after the game renderer would introduce a second presenter.

- Add a pipeline for CUI vertices, indices, clip rectangles and shading modes.
  Cover glyphs, images, solid fills, rounded corners, borders, shadows and dithering.
- Implement the texture callbacks for R8 font coverage and RGBA8 images. Support partial atlas updates with a source stride.
  Keep replaced textures and frame buffers alive until the GPU completes their last use.
- Define color conversion and blending for each surface format. Compare translucent edges on light and dark backgrounds.
- For a desktop frame, clear to the GUI background and draw the commands.
  For an overlay, draw after scene quads and the HUD. Preserve the scene color and present once.
- Rebuild resources that depend on the surface after a revision change. Skip zero-sized surfaces.
  On deferred presentation, retain the last displayed geometry and schedule a retry.

## Game integration

Keep the [game loop](../../../src/fpas/std/game/desktop.fpas) in control of simulation steps, waits and input delivery.
Offer the shared GUI frame as an optional layer. Preserve the sprite controls in [Std.Game.Ui](../../pascal/std/game/ui-input.md).

1. Use the [shared routing rules](contract.md#route-each-event-once) for the overlay, sprite controls and game world.
   Keep pointer routing in FPAS. Use `cui_dispatch_input` only for key, text and focus events.
2. Resolve pointer targets against the last displayed frame. Keep GUI points independent of camera transforms and scene scaling.
3. Translate accepted GUI messages to ordered game commands. Keep CUI state out of simulation snapshots and replays.
   A GUI timer can redraw a paused game without advancing the simulation.
4. Commit new input geometry only after [successful presentation](../../../src/fpas/std/game/loop/desktop/presentation.fpas).
   Test a failed resize frame between a pointer press and release.

## Renderer selection

Use the same desktop selection rules on Win32, X11 and Wayland.
`Automatic` is the default selection policy. Report the active renderer as `Vulkan` or `Software`.

| GUI request | Startup behavior |
| --- | --- |
| `Gui.Renderer.Automatic` | Try hardware Vulkan. If unavailable, release partial graphics resources and start software rendering on the same window. |
| `Gui.Renderer.Vulkan` | Require the FPAS Vulkan presenter. Return `RendererUnavailable` if no suitable Vulkan device can present. |
| `Gui.Renderer.Software` | Start the CUI software renderer without loading Vulkan. |

For automatic selection, use software when the [Vulkan device](../../pascal/std/graphics/vulkan/setup.md) is a CPU device.
Keep explicit requests strict. Report a window creation failure separately from renderer availability.
Apply the fallback only at desktop startup. A game overlay uses the active game presenter throughout its lifetime.

Remove `Gui.Renderer.OpenGl`, `Gui.Renderer.Direct3D12` and [Std.Ui.Gui.OpenGl](../../pascal/std/ui/gui/opengl.md).
This removes GLSL image generation with `Render` and private contexts with `WithContext`.
A general shader API for `Std.Graphics` is outside this migration.

## Acceptance

Show the same desktop view with software and Vulkan on Win32, X11 and Wayland.
Test automatic selection with hardware Vulkan, a CPU device alone and a missing Vulkan loader.
Verify that an explicit Vulkan request fails when the loader is absent and that software starts without it.
Measure startup, memory use, frame time and idle wakeups for both renderers.
Compare geometry, text, clips and colors at two scale factors. Document any permitted pixel differences.
Verify that a game overlay draws in one presentation and a menu click never reaches the world.
Defer presentation during a DPI change on the desktop and in a game. Check capture, caption hits and widget targets.
Force a retry and confirm that the host emits each action and platform command once.
Exercise atlas growth, image replacement, surface recreation and shutdown with work in flight.
