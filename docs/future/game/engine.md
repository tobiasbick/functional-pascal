# Milestone 4. The 2D game engine

Milestone 4 covers 2D games only. Target side-scrollers, turn-based strategy and real-time settlement simulations.
[`Std.Game`](../../pascal/std/game.md) provides the deterministic session.
The [remaining units](architecture.md#planned-game-units) have [reserved names](../../specs/std-namespaces.md#reserved-names).

Connect the session to a small [MVU host](../../pascal/std/ui/mvu.md) in step 4.2.
The first interactive example moves a character between two points, follows it with the camera and plays one footstep per ground contact.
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

These checks use recorded input. The [host](#42-host-and-effects) will supply window events and apply live effects.

## 4.2. Host and effects

1. Keep session operations on one owner thread. Start one [thread scope](../../pascal/std/execution/threads.md) if background work is needed.
   Share the task scope with the [MVU runner](../../pascal/std/ui/mvu/runner.md).
   Reserve audio and decoder capacity before admitting other work. Do not nest `Threads.Run`.
2. Drive the [native window loop](milestone-1/window.md) directly. Do not start a second event loop with `Gui.Run`.
   Wake for input, a requested frame, pending work or the next real-time tick. An idle turn has no tick deadline.
3. Commit updates before applying effects. Give one-shot events a step and sequence number.
   A redraw, resize or repeated view evaluation must not play another footstep.
4. Map draw descriptions to [`Std.Graphics`](graphics.md). Map sound cues to [`Std.Audio`](audio/README.md).
   Resource owners stay in the application host. Pass only IDs, positions and values through the model.
5. For headless tests, collect effects as values. Suppress playback while replaying historical actions after a load.
   Keep the same simulation result when a sound fails or a frame is skipped.
6. Stop admission, settle deferred work, stop audio and release graphics before the window and outer thread scope.

Keep the [session and device lifetimes](architecture.md#dependencies) separate.
The application owns the economy, turn rules, terrain costs, victory conditions and save format.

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
