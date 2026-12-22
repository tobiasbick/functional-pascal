# Milestone 4. The 2D game engine

Milestone 4 covers 2D games only. Target side-scrollers, turn-based strategy and real-time settlement simulations.
[`Std.Game`](../../pascal/std/game.md) provides the deterministic session.
The [remaining units](architecture.md#planned-game-units) have [reserved names](../../specs/std-namespaces.md#reserved-names).

[Night Mail](../../pascal/std/game/courier.md) connects the session to the [game host](../../pascal/std/game/host.md).
The example moves a character between two points, follows it with the camera and plays one footstep per ground contact.
The next step is [4.3. Presentation](#43-presentation).
Extend this example into the first of [three playable scenarios](#48-reference-scenarios).

## 4.1. Tick and input

The [session API](../../pascal/std/game.md) runs without a window or sound device.
A fixed-rate game and a turn-based game use the same update operation.

| Operation | Behavior |
| --- | --- |
| `Start` | Validate the timing mode and queue capacity. Start at step zero with the initial model and empty queue. |
| `MapKey`, `QueueAction` | Map input to actions. Order actions by target step and sequence number. Keep both edges of a tap and clear held keys on focus loss. |
| `Step` | Commit one update without a clock. Return ordered effects with step and sequence numbers. The game decides when a turn ends. |
| `AdvanceTime`, `AdvanceClock` | Use a duration or [monotonic sample](../../pascal/std/time.md). Run due ticks up to the limit. Report remaining debt, interpolation and persistent overload. |
| `SetPaused` | Preserve pending input and time credit. Reset the clock baseline across a pause or suspension. |
| `Describe` | Produce a frame from the committed snapshots. Use the latest model while whole ticks remain due. |

The default rate is 20 Hz with a limit of five ticks per pass.
The [session checks](../../pascal/std/game/testing.md) verify two ticks and 25 ms left after a 125 ms interval.
The [replay](../../pascal/std/game/testing.md#compare-replays) checks the model and ordered effects at every step.
Turn-based tests keep the same player through several orders until an explicit end-turn action.

### Verification

The checks used the working tree based on `6cf6dee5d` on Windows x86-64 and Ubuntu 26.04 x86-64 in WSL.
Both targets ran the native FPAS simulation without a window, renderer or audio session.
Use the [test commands](../../pascal/std/game/testing.md) with the published SDK.

| Check on each target | Expected result | Observed result |
| --- | --- | --- |
| Game tests in development and release modes | Keep the same tick counts, input order and effects in both builds. | All 20 tests passed in each mode. |
| Native SDK tests | Expose the public operations, reject internal imports and run the example from an empty directory. | All three tests passed. |
| Replay with simulated display updates at 30, 60 and 144 Hz | Match every manual step through a pause, focus loss and delayed updates. | All three runs ended at step 60 and position 30 with three taps and an empty queue. |
| [Standalone example](../../pascal/std/game.md#run-the-replay-example), `fpas run replay.fpas` | Apply a short tap once and match the manual replay. | The player reached position 4. The view showed 2.5. Step 2 emitted one dash effect. |

These checks use recorded input. The [desktop host](#42-host-and-effects) supplies window events and applies live effects.

## 4.2. Host and effects

[`Std.Game.Host`](../../pascal/std/game/host.md) drives the session on one owner thread.
[`Std.Game.Desktop`](../../pascal/std/game/desktop.md) owns the [native window loop](milestone-1/window.md),
[`Std.Graphics`](graphics.md) and optional [`Std.Audio`](audio/README.md) output.
The [simulation and device lifetimes](architecture.md#dependencies) are separate.
The application owns the economy, turn rules, terrain costs, victory conditions and save format.

| Operation | Behavior |
| --- | --- |
| Start | Share one [thread scope](../../pascal/std/execution/threads.md) with the [MVU runner](../../pascal/std/ui/mvu/runner.md). Reserve output and decoder slots before game jobs. |
| Wait | Wake for input, a worker report, a requested frame or a real-time tick. An idle turn has no periodic deadline. |
| Commit | Wait for required actions and order them by step and sequence. Deliver effects only after the update commits. |
| Replay | Collect all effects as values. Advance the live cursor silently for historical steps. |
| Present | Resolve textures and sound cues outside the model. A failed sound or deferred frame leaves the simulation unchanged. |
| Close | Stop admission, settle jobs and release audio, graphics, the window and the thread scope in that order. |

### Host verification

The checks used the working tree based on `0b65c9d37` on Windows x86-64 and Ubuntu 26.04 x86-64 in WSL.
Windows used Win32, Vulkan and WASAPI. WSLg used Wayland and X11 with Mesa Lavapipe and PulseAudio.
The audio rates below describe the Windows mix and the Linux client stream.
Use the [test commands](../../pascal/std/game/testing.md#test-a-native-window) and the [Night Mail sources](../../pascal/std/game/courier.md#run-the-example).
For the example, run `fpas run main.fpas --` followed by the arguments in the table.

| Check | Expected result | Observed result |
| --- | --- | --- |
| Game tests with desktop and audio checks enabled | Match the owner, worker, presentation and cleanup rules in development and release modes. | All 35 tests passed in both modes on Win32, Wayland and X11. |
| `fpas test --filter Tests.Native.Game tests/native/native-tests.fpasproj` | Check the public reference and private imports. Build both examples in empty directories. | All five SDK tests passed on Windows and WSL. The four Night Mail sources also ran outside both checkouts. |
| `--headless` | Compare every step and contact of a complete round trip. | Both targets reached 416 and returned to 160 after 256 steps. All 64 contacts matched. Replay released no cues. |
| `--once` | Play one sound per contact. | All three backends reached position 196 at step 18. Four cues started and ended at 48000 Hz. |
| `--wake --mute` | Wake a waiting turn with a worker report. | Win32 and Wayland each reported one wake and one step to position 162. |
| `--replay` | Keep all historical contacts silent. | Win32 and X11 reached position 192 at step 16 with four historical contacts and zero submissions. Deferred Windows frames did not repeat effects. |
| `--turns`, eight Enter presses, redraw and resize | Preserve position and contact count during redraws. | An isolated X11 window reached position 176. It presented 13 frames and played two cues to completion. With `--mute` it counted two muted cues. |
| `--turns --mute`, pause and change direction | Hold the picture during pause and follow the courier on the return trip. | Four Enter presses and a redraw during pause left the X11 pixels unchanged. A separate 136-step run turned at 416 and reached 400 with 34 contacts. |

### Failure checks

- With `--once --output unavailable-endpoint`, Win32 and Wayland reported `NoOutput` and four muted cues.
  With `--once --mute`, Win32 and X11 reported four muted cues without an error. Both cases reached position 196.
- The [desktop checks](../../pascal/std/game/testing.md#test-a-native-window) forced a bad camera during a pending job.
  The owner reported the frame error and then ran another window in the same process on all three backends.
  A rejected cue and a missing WAV file left the valid clip free to finish once.

## 4.3. Presentation

Use the [verified sprite contract](graphics.md#23-ordered-sprites-and-assets) in the host.
`Std.Game.Scene2D` describes objects and layers. `Std.Game.Animation` selects sprite frames.
`Std.Game.Camera2D` supplies the view of each layer.
In a turn-based game, the host can animate a move between committed cells while the simulation waits for the next order.
Skipping that animation must leave the unit at the same cell with the same movement budget.

1. Keep stable asset names, frame indices and tick counters in the model.
   Decode the [atlas](../../pascal/std/graphics/png.md) once and map its name to a live texture outside the simulation.
2. Select the frame by tick. Set `Quad.Source` to its texel rectangle.
   Express `Destination` at the ground contact and `Pivot` in destination pixels. Test `Quad.Bounds()` before culling.
   A horizontal flip changes sampling without moving the ground contact.
3. Emit [quads](../../pascal/std/graphics.md#draw-a-frame) in stable layer and ground order.
   Place related art in the same atlas. Let the renderer combine adjacent commands.
   Texture order must never override the order of overlapping sprites.
4. On `Presented`, save `Report.View` with the layer transforms and UI layout for that frame.
   Keep the last displayed values on a deferred draw. A redraw or resize must not advance animation.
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

### Parallax scrolling

Give each layer a horizontal and vertical scroll factor. Derive its offset from the same camera position on every frame.
At unit zoom, move the camera 100 pixels to the right.
The playfield must move 100 pixels left. A background with a factor of 0.25 must move 25 pixels left.
Keep the [heads-up display](#47-game-ui) fixed when the camera moves or zooms.

Each [graphics frame](../../pascal/std/graphics.md#draw-a-frame) has one camera.
For multiple layers, transform each layer's sprites into the same logical pixel grid before submission.
Append the UI in grid coordinates. Submit one frame with the camera at the origin and zoom set to one.

Use the same rounded edges for adjacent tiles. Wrap repeating backgrounds in both directions, including at negative positions.
Check for seams during scrolling, reversal, zoom and resize. Returning to the starting position must restore every layer exactly.
Use the playfield transform for picking. Resolve collisions in world coordinates, independently of camera motion.

### Sound cues

For a crowded scene, rank short effects by explicit priority, distance and stable ID.
Cap repeated nearby sounds. Reserve capacity for music and critical cues.
Treat spatial mixing as an optional presentation policy. Keep the offline mixer usable on its own.

## 4.4. Tile maps

Separate the logical grid from its projection in `Std.Game.Tilemap`.
Store terrain, occupants and building footprints by cell. Changing the view must preserve cell IDs, neighbors, distances and routes.

| Logical grid | View | Neighbors and distance on an open grid |
| --- | --- | --- |
| Square, column and row | Orthogonal tiles or isometric diamonds | Four edge neighbors and Manhattan distance. With equal-cost diagonals, use eight neighbors and Chebyshev distance. |
| Hexagonal, axial coordinates `q` and `r` | Pointy-top or flat-top hexagons | Six edge neighbors. With `s = -q - r`, take the largest absolute difference across `q`, `r` and `s`. |

1. Project a cell into world pixels. Apply the camera transform after projection.
   For picking, start with the [last displayed viewport](../../pascal/std/graphics/coordinates.md#select-a-world-pixel).
   Convert the pointer to grid pixels. Invert the saved playfield transform and the map projection once each.
   Test the candidate against the actual cell boundary.
2. Use a stable cell order to resolve shared edges and vertices. Reject clicks outside the map or viewport.
   Test centers, corners and both sides of each edge at different zoom levels and after resize.
3. Support terrain, object and overlay layers. Use one set of occupied cells for previews, placement and removal.
   Check every cell before committing a multi-cell building. A rejected placement must leave all cells unchanged.
4. Divide large maps into regions. Use signed cell coordinates and floor division on both axes.
   Let the host load regions on demand and cap resident storage. Keep logical cell IDs stable when regions leave memory.
   Check footprints across region boundaries and reload regions in different orders.

Switch one square map between orthogonal and isometric views. Repeat with both hex orientations on one hex map.
At each cell center, projection followed by picking must return the original cell.

## 4.5. Movement and collisions

Use `Std.Game.Physics2D` for fixed-step movement, gravity and collision with solid tiles and platforms.
Start with axis-aligned rectangles. Resolve simultaneous contacts in a stable order.
Keep contact bounds independent of sprite frames, pivots, camera zoom and parallax.

Check landing, jumping, wall contact and movement across tile seams.
Move a body far enough to cross a thin wall in one tick. It must stop at the wall.
Replay the same jump at different frame rates and compare the landing tick and position.

## 4.6. Navigation

Use `Std.Game.Navigation` for reachable cells within a movement budget and deterministic A* paths.
Take neighbors from the logical grid. The game supplies passable cells, movement costs and rules for diagonal moves.
Use stable neighbor and tie order. The estimated remaining cost must never exceed the cheapest legal route.

Check equal-cost alternatives, blocked destinations and routes across region boundaries on both grids.
When a path changes, invalidate affected routes. Reject stale worker results by region revision.
Compare the highlighted movement range with actual travel costs. Panning the camera must preserve the route.

## 4.7. Game UI

Use `Std.Game.Ui` with [MVU](../../pascal/std/ui/mvu.md) for a heads-up display (HUD), menus, panels, dialogs and tooltips.
Draw the UI after the world with `Std.Graphics` in the same window and event loop.

1. Provide layout, themes, text, buttons, lists and scroll areas. Start with a bitmap font atlas and a fallback glyph.
   Measure and draw text with the same metrics. Clip child controls to their visible area.
2. Keep screen coordinates independent of camera zoom. Use the displayed layout for hit testing after a resize.
3. Give a modal dialog exclusive input until it closes. Otherwise, send pointer events to the control that captured the pointer.
   Track keyboard focus. Support drag and drop. Cancel a drag and release capture on focus loss.
   Pass only unconsumed input to the world when no dialog blocks it.
4. Turn accepted game commands into ordered actions. Keep hovering, scrolling and opening a panel independent of simulation time.

Click a button over a map cell. Only the button must react.
Drag an item across the map, then cancel. Check that the inventory and the map stay unchanged.
Open a modal dialog over a running scene and check keyboard navigation, focus restoration and blocked world input.

## 4.8. Reference scenarios

Use three small, playable prototypes to verify the shared units. Keep their rules and original assets in the applications.

| Scenario | Playable sequence | Acceptance |
| --- | --- | --- |
| Side-scroller | Run and jump between platforms. Follow the character past repeating parallax layers. Show a HUD and a pause menu. | The camera reverses without seams. Each footstep plays once. The HUD stays fixed. |
| Turn-based strategy | Select a unit on a hex map. Show its range, move it to a city and end the turn from a panel. | Both hex orientations give the same cost and route. An idle turn consumes no moves. |
| Real-time settlement | Place a workshop on a square map. Send a carrier across a region boundary. Inspect stock in a panel. | Orthogonal and isometric views agree on placement, delivery and inventory. |

### Save and resume

Capture the committed step, model, random state and pending actions with their sequence numbers.
Let the application version and store this data. Recreate device resources in the host.
Compare a resumed turn and a resumed delivery with uninterrupted runs. Historical actions must never repeat an audible cue.
Expand the settlement into the [first game](first-game.md) in milestone 5.

## Acceptance

- Record an action trace for each scenario. Cover pause, focus loss, two actions on one step and a delayed update.
  Replay it at 30, 60 and 144 display frames per second and in headless mode without audio.
  Compare canonical state and ordered effect IDs at each checkpoint.
- Test different worker completion orders. Commit results in a defined order at the same simulation boundary.
  If a required result is late, wait at that boundary while keeping the host responsive.
- Count tick duration, accumulated debt, visible sprites, draw calls, active voices and queue occupancy.
  Separate simulation time from GPU waits, decoder time and audio device latency.
- Verify that a paused scene or idle turn with no animation or sound has no periodic redraw or mixer work.
- Build each interactive example and its headless replay with the installed SDK. Keep application imports out of the standard library.
