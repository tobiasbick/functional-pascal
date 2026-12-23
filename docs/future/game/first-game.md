# Milestone 5. An isometric settlement

Expand [Lamp Relay](../../pascal/std/game/missions.md#deliver-the-lamps) from [step 4.8](engine.md#48-reference-scenarios) into a portable game with original pixel art and an open-ended world.
The prototype has six lamps, a depot and a [resumable delivery](../../pascal/std/game/missions-save.md).
The game adds production, a return journey and a changing supply of light.
Start with a short playable scenario. The scenario below tests the engine. The final game design remains open.

Use [tile maps](../../pascal/std/game/tilemap.md) and the [2D camera](../../pascal/std/game/camera2d.md).
Use [navigation](../../pascal/std/game/navigation.md) for routes and the [game UI](../../pascal/std/game/ui.md) for controls.
Keep lamp production, reservations, visibility, region generation and the save format in the game.

## First playable cycle

A settlement keeps paths through fog open by supplying beacons with light.
The player places a workshop and a beacon. A carrier delivers a charged lamp to the beacon and returns an empty lamp.
Light reveals a new path. The player chooses which path to maintain with a limited supply of lamps.

| Step | Player action and observable result | Acceptance |
| --- | --- | --- |
| 5.1 | Pan and zoom over a small map. Select a diamond-shaped tile. | Highlight and placement agree at edges, across zoom levels and after resize. |
| 5.2 | Place a workshop, a path and a beacon. | Preview valid cells. Reject blocked footprints without spending stock. |
| 5.3 | Start production and assign a carrier. | Charging, reservation, pickup, delivery and return conserve the number of lamps. |
| 5.4 | Block a path during a delivery. | Replan or wait. Release a cancelled reservation exactly once. Never duplicate cargo. |
| 5.5 | Extend the path into a second region. Turn a beacon off and on. | Visibility and route access change on the correct tick. Existing workers can return safely. |
| 5.6 | Save during a delivery, quit and resume. | The same later actions give the same cargo, charge, route, visibility and inventory. |

Use the [game input binding](../../pascal/std/game/ui-input.md) for the building menu, stock display and carrier orders.
Keep the controls fixed while the camera moves. A click on a control must never place a building underneath it.
Keep the end state playable. Let the player recover a lamp or reroute a carrier after a beacon goes dark.
Prove this cycle on a finite map before adding world generation.

## Isometric view

- Use the [isometric projection](../../pascal/std/game/projection.md) of a square grid. Keep buildings, roads and routes in cell coordinates.
  For 64 × 32 diamonds, project cell centers to `x = (column - row) × 32` and `y = (column + row) × 16`.
  Apply the camera transform after projection. Use the same origin for drawing and hit testing.
- Undo viewport, zoom and camera transforms before picking.
  For coordinates relative to the map origin, recover `column = x/64 + y/32` and `row = y/32 - x/64`.
  Use the tile map's edge rule for selection, placement previews and committed footprints.
- Draw ground first. Sort upright objects by ground contact, then by a stable ID.
  Split roofs or other occluding pieces into layers. Clip by sprite bounds.
- Convert map events to cues once. Use softer distant sounds, short delivery effects and a separate music level.
  Keep a visual change for each state that sound communicates.

## Grow the world

1. Configure [`Std.Game.Tilemap`](../../pascal/std/game/regions.md#set-a-region-budget) for 32 × 32 cells per region. Use signed coordinates and floor division.
   Column −1 belongs to region −1 at local column 31. Test all four quadrants.
2. Derive a repeatable [random state](../../pascal/std/math/random.md) from world seed, generator version and region coordinates.
   Give terrain and resources separate sequences. Sample shared boundaries in world coordinates.
3. Generate regions in different orders and compare cells and borders.
   Keep generated terrain separate from player changes. Attach a revision to edited paths and invalidated routes.
4. Supply terrain and road costs to [`Std.Game.Navigation`](../../pascal/std/game/navigation.md). Start with `FindPath` on the small map.
   Check `Route.IsCurrent` before assigning a delivery. Change the rule revision when travel permissions change.
   Add a graph of region exits only after measuring route searches. Invalidate affected exits when a path changes.
5. Give detailed simulation to active work, including offscreen deliveries.
   Freeze only regions with no pending work. For later coarse simulation, compare each resumed state with a full tick run.
6. Set explicit budgets for resident terrain, pending loads and route work per tick.
   Evict inactive regions after saving changes. Discard obsolete job results by region ID and revision.
   Keep rendering and simulation independent of storage completion order.

## Save and resume

Store a format version, generator version, seed, tick, random states, stable IDs and changed regions.
Include inventories, reserved stock, carried goods, open jobs, route progress and scheduled events.
Save at a [committed tick boundary](engine.md#save-and-resume). Never persist native handles, textures, active voices or partial rendering work.

Use the [file operations](../../pascal/std/io/fs/file.md) for a complete write and replacement.
Validate sizes, versions, references and conservation rules before publishing a snapshot or replacing the live model.
Test interrupted writes, missing regions, invalid references, unsupported versions and an exhausted storage budget.
A failed save must leave the previous complete save readable.

## Delivery and long runs

Keep the project, feature tests, original assets and play instructions together under `apps/`.
Group model, update, view and tests by feature. Keep navigation, shared state and device ownership in the shell.
Build outside the repository with the installed SDK. Add no application dependency to SDK verification.

- Run a scripted headless session for 100000 ticks. Compare uninterrupted play with repeated save and resume.
- Repeat with 100, 1000 and 10000 simulated carriers. Track tick times, route backlog, memory, active regions and stock invariants.
  These sizes define measurement cases. Record the sustainable population on each reference system.
- Traverse new regions and revisit old ones. Confirm that resident storage stays within its budget as exploration grows.
- Inspect an interactive run for stable pixel placement, readable paths, correct occlusion and synchronized cues.
  Repeat with audio unavailable and ensure the complete cycle remains playable.

[Back to the roadmap](README.md)
