# Phase 11. Graphics and audio

Use [bounded streams](03-streams.md), [Unicode](04-text.md), [format limits](05-serialization.md) and [diagnostics](09-system.md).
Keep decoding independent of physical devices. Reuse the [graphics](../../pascal/std/graphics.md) image model and [audio](../../pascal/std/audio.md) session conventions.

## 11.1. Read and render SVG

1. Define a supported profile for the root viewport, view box, groups, paths, basic shapes, colors, opacity and transforms.
   Parse through the existing [XML reader](../../pascal/std/encoding/xml.md).
   Reject unsupported external references and scripts. Bound nesting, path commands and referenced objects.
2. Separate parsing from drawing. Resolve inherited properties and transforms into an immutable scene.
   Report invalid numbers, unsupported elements and cyclic local references with source locations.
3. Rasterize fills, strokes and clipping to a caller-selected size.
   Define winding rules, alpha representation and curve tolerance. Check dimensions and pixel budgets before allocation.
4. Evaluate text using [TrueType](../../pascal/std/graphics/truetype.md) and explicit font sources after geometry tests pass.
   Document unsupported font and filter features. Keep browser layout outside the renderer.

## 11.2. Decode and encode animated GIFs

- Read the logical screen, global and local palettes, transparency, interlacing, frame rectangles and loop information.
  Bound frames, decoded pixels and compressed input independently.
- Decode one frame at a time. Apply disposal to the previous frame before drawing the next one.
  Save only the region needed for restoration. Define caller ownership of retained frames.
- Preserve encoded delays. Apply minimum playback delay in the player policy.
  Use a simulated clock to test loops, pause, restart and large elapsed intervals.
- Write indexed frames first. Add deterministic palette reduction for full-color input as a separate step.
  Test transparent entries, palette changes, partial rectangles and end markers with an independent decoder.

## 11.3. Capture audio

Coordinate the device contract with the [real-time media plan](../api-clients/README.md).
This phase owns local capture and conversion. Keep network negotiation, WebRTC and SIP in that plan.

1. Describe devices, supported layouts, rates, frame counts and timestamps.
   Separate enumeration, permission checks, opening, capture and shutdown. Opening must be explicit.
2. Build a simulated source that produces known PCM blocks and scheduled gaps.
   Feed a bounded queue. Document overflow behavior and count lost frames and discontinuities.
3. Convert sample formats, channel layouts and rates outside the device callback.
   Preserve conversion state across blocks. Track elapsed frames independently of callback timing.
4. Add native input adapters after checking the capabilities of the existing [audio backends](../../pascal/std/audio/device.md).
   Test permission refusal, default-device changes, removal during capture, cancellation and repeated open and close.
5. Connect capture to a local consumer with explicit backpressure.
   Keep recording and network transmission separate from opening an input device.
   Use synthetic samples for automated checks and record permission-dependent hardware tests separately.

## Acceptance

- Compare SVG raster output with reviewed reference images at multiple scales.
  Record the tolerance and compare geometry boundaries separately from antialiasing.
- Verify every GIF frame, delay and disposal result against a reference sequence.
  Reject truncated or oversized inputs before crossing the configured budget.
- Measure capture delay, drift, queue depth, lost frames and shutdown time with synthetic loopback input.
  Record device and backend coverage without storing personal recordings.
- Run a final offline consumer with configuration reload, cached images, simulated audio and metrics.
  Verify stable results after replay and release all device, file and worker resources on early exit.

[Roadmap](README.md) · [Verification](verification.md)
