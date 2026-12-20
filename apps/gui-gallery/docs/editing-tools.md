# Editing tools

Select **Editing tools** or run the gallery with `editing`.

- **Property inspector** edits the transform and material of a crate. Expand **Shadows** to edit the layer.
- **Flame graph** starts on Physics in frame 4813. Click a span to show its duration. Double-click to zoom.
  The clock starts at noon UTC on 1 January 2025. Durations remain relative to each span.
- **Curve editor** edits the easing curve. Drag the selected key or its handles. Double-click to add a key.
- **Gradient editor** edits the flame color and opacity over time. Click the ramp to insert a stop.
- **Timeline editor** plays a five-second shot at 24 frames per second. The initial loop runs from 0.5 to 4.5 seconds.
  Click Play or press Space with the timeline focused. Drag the range markers to change the loop.
  Select a key or track name to edit its curve below the timeline. Both views share the same keys.
  Locked tracks cannot be edited. Drag the sound clips or trim their edges.

Leaving the page pauses playback and keeps your edits. The sample data lives in memory.

![Inspector, profile, curve, color ramp and animation tracks](images/editing.png)

The [Linux pixel test](../tests/pixels.fpas) compares the page with the reviewed native frame at 1240 × 2360 and scale 1.
CUI provides individual specimens in `tests/component_shots.c`. Its gallery has no combined page for these tools.

[Model](../src/pages/editing/state.fpas) · [Capture generator](../src/pages/editing/capture.fpas) ·
[View](../src/pages/editing/view.fpas) · [Update](../src/pages/editing/update.fpas) ·
[Tests](../tests/editing.fpas) · [Gallery](../README.md#gallery-navigation)
