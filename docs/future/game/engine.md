# Milestone 4. Game sessions

Build `Std.Game` around a deterministic simulation and a small [MVU host](../../pascal/std/ui/mvu.md).
The first example moves an animated character between two points, scrolls the camera and plays a footstep at each contact.
The same input file must also run without a display or audio device.

## Proposed operations

| Operation | Inputs | Result |
| --- | --- | --- |
| `Start` | Initial model, update, view and validated tick settings | A simulation session with tick zero and an empty action queue |
| `QueueAction` | Action, target tick and sequence number | Accept once or reject a past tick, duplicate or full queue |
| `Step` | Session | Consume the actions due on the next tick, advance one tick and return its ordered effects. |
| `AdvanceTime` | Session and elapsed monotonic time | Call the same step operation for each due tick. Return effects, remaining debt and interpolation fraction. |
| `Describe` | Committed state and interpolation fraction | A frame description without sound, I/O or model changes |

Keep the action queue inside the session. Both manual and timed steps consume it in tick and sequence order.
The host can call `Describe` repeatedly without advancing time.

## 4.1. Tick and input

- Let the application supply an initial model, an update, a view and settings for the simulation rate and catch-up limit.
  Store the tick number, ordered actions and simulation state as values. Return the next model and effects.
- Start at 20 updates per second. Measure elapsed time with a [monotonic clock](../../pascal/std/time.md).
  Carry the remainder across frames. At 20 Hz, 125 ms advances two ticks and leaves 25 ms.
- Convert physical input to application actions. Assign each action a tick and sequence number before updating.
  Preserve a press and release between two ticks. Keep held state separately. Clear it on focus loss.
- Process at most five overdue ticks per pass before returning to window events.
  Preserve remaining debt during normal load. On pause or suspension, reset the real-time baseline on resume.
  If a whole tick remains due, display the latest committed state without extrapolation. Report persistent overload.
- Allow a headless caller to advance an exact number of ticks without consulting a clock.
  Keep wall time, device latency, thread completion order and interpolation out of the simulation.

## 4.2. Host and effects

1. Keep session operations on one owner thread. Start one [thread scope](../../pascal/std/execution/threads.md) if background work is needed.
   Share the task scope with the [MVU runner](../../pascal/std/ui/mvu/runner.md).
   Reserve audio and decoder capacity before admitting other work. Do not nest `Threads.Run`.
2. Drive the [native window loop](milestone-1/window.md) directly. Do not start a second event loop with `Gui.Run`.
   Use the next simulation tick, requested frame and pending host work to choose the next wake.
3. Commit updates before applying effects. Give one-shot events a tick and sequence number.
   A redraw, resize or repeated view evaluation must not play another footstep.
4. Map draw descriptions to [`Std.Graphics`](graphics.md). Map sound cues to [`Std.Audio`](audio/README.md).
   Resource owners stay in the application host. Pass only IDs, positions and values through the model.
5. For headless tests, collect effects as values. Suppress playback while replaying historical actions after a load.
   Keep the same simulation result when a sound fails or a frame is skipped.
6. Stop admission, settle deferred work, stop audio and release graphics before the window and outer thread scope.

Keep generic session and time operations in `Std.Game`. Add separate camera, sprite or tile units only when the example uses each independently.
The [first game](first-game.md) owns its economy, terrain rules, path costs and save format.

## 4.3. Presentation

Use the [verified sprite contract](graphics.md#23-ordered-sprites-and-assets) in the host.

1. Keep stable asset names, frame indices and tick counters in the model.
   Decode the [atlas](../../pascal/std/graphics/png.md) once and map its name to a live texture outside the simulation.
2. Select the frame by tick. Set `Quad.Source` to its texel rectangle.
   Express `Destination` at the ground contact and `Pivot` in destination pixels. Test `Quad.Bounds()` before culling.
   A horizontal flip changes sampling without moving the ground contact.
3. Emit [quads](../../pascal/std/graphics.md#draw-a-frame) in stable layer and ground order.
   Place related art in the same atlas. Let the renderer combine adjacent commands.
   Texture order must never override the order of overlapping sprites.
4. Save `Report.View` only on `Presented`. A deferred attempt or resize must not advance animation.
   Reuse uploads across a resize. Recreate them after a renderer change and discard the old IDs.
5. Budget the command list before drawing. Use `Report.Sprites`, `Report.DrawCalls` and `Report.BufferBytes`
   for diagnostics outside the simulation. Keep performance counters out of replay data.

| Feature | First contract | Verification |
| --- | --- | --- |
| Camera | Keep a world position, integer zoom and viewport. Interpolate between committed positions for display. | The same world point maps back through the last displayed transform at every zoom. |
| Animation | Select an atlas frame by elapsed ticks and duration. Support repeating and one-shot sequences. | Zero, one and several simulation steps per frame produce the same animation phase at the same tick. |
| Visibility | Test sprite bounds against the viewport, including overhanging artwork. | A tall object remains visible when its pivot is offscreen. |
| Ordering | Preserve layer, ground contact and a stable ID for ties. Split overlapping tall artwork where one sort key is insufficient. | Two actors can pass in front of and behind a building without flicker. |
| Sound | Attenuate cues by listener distance and derive stereo pan from relative screen position. Keep music independent of the camera. | Moving the camera changes audible balance without changing the model or replaying a cue. |

For a crowded scene, rank short effects by explicit priority, distance and stable ID.
Cap repeated nearby sounds. Reserve capacity for music and critical cues.
Treat spatial mixing as an optional presentation policy. Keep the offline mixer usable on its own.

## Acceptance

- Record an input trace including a pause, focus change, two actions on one tick and a delayed update.
  Replay it at 30, 60 and 144 display frames per second and in headless mode.
  Compare canonical state and ordered effect IDs at each checkpoint.
- Test different worker completion orders. Commit results in a defined order at the same simulation boundary.
  If a required result is late, wait at that boundary while keeping the host responsive.
- Count tick duration, accumulated debt, visible sprites, draw calls, active voices and queue occupancy.
  Separate simulation time from GPU waits, decoder time and audio device latency.
- Verify that a paused, unchanged scene with silent audio has no periodic redraw or mixer work.
- Build the interactive example and its headless replay as SDK consumers. Require no application imports in the standard library.
