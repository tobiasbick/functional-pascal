# Milestone 4. The 2D game engine

Milestone 4 covers 2D games only. Target side-scrollers, turn-based strategy and real-time settlement simulations.
[`Std.Game`](../../pascal/std/game.md) provides the deterministic session.
The [game UI](../../pascal/std/game/ui.md) handles interaction in the same window as the scene.

[Night Mail](../../pascal/std/game/courier.md) connects the session to the [game host](../../pascal/std/game/host.md).
The example moves a character between two points, follows it with the camera and plays one footstep per ground contact.
[Lantern Isles](../../pascal/std/game/isles.md) uses the same host to edit two maps in four views.
The [Night Mail delivery](../../pascal/std/game/jump.md) uses the [collision world](#45-movement-and-collisions).
[Travel mode](../../pascal/std/game/travel.md) uses [navigation](#46-navigation) to plan and price a route.
[Harbor Lights](../../pascal/std/game/harbor.md) uses panels, keyboard commands and drag and drop over a live chart.
[Beacon Watch and Lamp Relay](../../pascal/std/game/missions.md) complete the [three reference scenarios](#48-reference-scenarios).
The [next milestone](first-game.md) expands the settlement.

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

The [desktop host](../../pascal/std/game/desktop.md) uses the [sprite contract](graphics.md#23-ordered-sprites-and-assets).
[`Std.Game.Scene2D`](../../pascal/std/game/scene2d.md) orders visible sprites and keeps the displayed geometry.
[`Std.Game.Animation`](../../pascal/std/game/animation.md) selects atlas frames by tick.
[`Std.Game.Camera2D`](../../pascal/std/game/camera2d.md) tracks a target and supplies a transform for each layer.

| Feature | Behavior |
| --- | --- |
| Assets | Decode the [atlas](../../pascal/std/graphics/png.md) once. Refer to it by name. Reuse the uploads across resizes and rebuild the name table on each new renderer. |
| Animation | Sample a repeating or one-shot sequence at an elapsed tick. Redraws do not advance the sequence. |
| Ground contact | Set the destination at the contact and the pivot in destination pixels. Use the same bounds as `Quad.Bounds()` before culling. A flip changes only sampling. |
| Order | Draw by layer, ground row and stable ID. Split tall artwork into parts when an actor can pass between them. Combine only adjacent compatible commands. |
| Picking | Save the reported viewport, transforms and HUD regions together after presentation. Retain all three on a deferred frame or a surface change. |
| Turns | [Animate a committed move](../../pascal/std/game/host.md#animate-a-turn) while the simulation waits. Skip to the same destination without spending more movement points. |
| Budget | Reject excess visible copies before drawing. Keep sprite, draw call and buffer measurements outside the replay. |

### Parallax scrolling

Each layer applies its own horizontal and vertical scroll factors to the same camera position.
The [transform](../../pascal/std/game/camera2d.md#scroll-each-layer) rounds the translation once.
The scene repeats copies on either axis and places adjacent edges at the same coordinate, including at negative positions.
It submits a single frame with a neutral camera. The HUD uses the logical grid independently of world zoom.
Use the displayed playfield for picking. Keep collision calculations in world coordinates.

### Sound cues

The optional [sound policy](../../pascal/std/game/sound.md) ranks short effects by priority, distance and stable ID.
It caps nearby repetitions and reserves capacity for music and critical cues.
The listener follows the displayed camera. A position change adjusts existing voices without restarting them.
Music keeps its original gain and pan. The [offline mixer](../../pascal/std/audio/mixer.md) needs no scene.

### Presentation verification

The checks used the working tree based on `178cf4232` on Windows x86-64 and Ubuntu 26.04 x86-64 in WSL.
Windows used Win32, Vulkan and WASAPI. WSLg used Wayland and X11 with Mesa Lavapipe and PulseAudio.
Use the [device test commands](../../pascal/std/game/testing.md#test-a-native-window).
For [Night Mail](../../pascal/std/game/courier.md#run-the-example), run `fpas run main.fpas --` with the listed arguments.

| Check | Expected result | Observed result |
| --- | --- | --- |
| Game tests in development and release modes | Verify camera, drawing, turns, playback and cleanup with the native services enabled. | All 55 tests passed in both modes on Win32, Wayland and X11. |
| Camera and repeat tests | Recover the selected pixel at zoom 1 through 64. Cover every visible pixel once during reversal and resize. | All zoom levels passed. Horizontal and vertical copies had no gaps or duplicate pixels. A camera move of 100 moved the playfield 100 and the distant layer 25. |
| Ordering and uploads | Keep a tall object with an offscreen pivot. Combine only adjacent sprites. Reopen with the same names. | Each renderer uploaded two images. Four overlapping sprites used three draw calls on all backends. |
| Full command limit | Repeat one pixel across a 128 by 128 grid in one draw. | All three backends drew 16384 sprites with one call and a 1048592-byte buffer. The next frame uploaded zero bytes. |
| Animated move and sound | Commit once. Suppress one nearby repetition. Move the listener while the remaining voice plays. | Each backend started one voice and accepted gain and pan changes. Further frames uploaded zero bytes. |
| `--headless` | Compare every pose, ground contact and picked point with the route. | Windows and WSL completed 256 steps. All 64 contacts matched and replay submitted no cues. |
| `--once` | Show the parallax scene and play each contact once. | All three runs reached position 196 at step 18. Four cues started and ended. The Windows mix and Linux client streams reported 48000 Hz. |
| `--once` counters | Share the two atlases across layers and the HUD. | All three runs reported two uploads, up to 11 sprites, two draw calls and 262160 buffer bytes. |
| `--animate --zoom --mute` and `--skip --mute` | End at the same position with one committed update. | Both reached 162 on all three backends. The move took 19 to 21 frames in the release runs, depending on timing. The skip took one frame. |
| `--turns --mute` with clicks, pause, redraw and resize | Hit the panel before the world. Keep the paused pixels and reuse uploads. | An isolated X11 window reached position 174 after nine steps. The paused images matched byte for byte. The panel remained clickable at 280 by 148 pixels with zoom two. |

### Presentation failure checks

- An empty or duplicate asset name failed before window setup. The scene tests rejected invalid sprites and missing names.
- A three-command budget rejected four visible sprites. A one-pixel repeating background exceeded the limit before expansion.
- A deferred or rebuilt frame retained the preceding viewport, transforms and hit targets.
- With `--once --output unavailable-endpoint`, Win32 and Wayland counted four muted cues and one output failure.
  Both still reached position 196.

## 4.4. Tile maps

[`Std.Game.Tilemap`](../../pascal/std/game/tilemap.md) separates the logical grid from its projection.
A change of view preserves cell IDs, neighbors, distances, routes and building footprints.

| Logical grid | View | Neighbors and distance on an open grid |
| --- | --- | --- |
| Square, column and row | Orthogonal tiles or isometric diamonds | Four edge neighbors and Manhattan distance. With equal-cost diagonals, use eight neighbors and Chebyshev distance. |
| Hexagonal, axial coordinates `q` and `r` | Pointy-top or flat-top hexagons | Six edge neighbors. With `s = -q - r`, take the largest absolute difference across `q`, `r` and `s`. |

The [projection](../../pascal/std/game/projection.md) maps a cell center to world pixels before the camera transform.
`Display.PickCell` starts with the [last displayed viewport](../../pascal/std/graphics/coordinates.md#select-a-world-pixel).
It inverts the saved playfield transform and projection once each. It tests the candidate cells against the actual tile outline.
The smallest in-bounds ID wins on shared edges and vertices. Points outside the map or viewport return `None`.

The [board](../../pascal/std/game/regions.md) stores terrain, occupants and overlays in regions.
Signed cell coordinates use floor division on both axes. The host chooses which regions to load and sets a limit on resident regions.
A snapshot retains edits and its revision. Reload order has no effect on cell identity.
The preview, placement and removal operations share one footprint. Each edit checks every member before it changes any region.

### Tile map verification

The checks used the working tree based on `94caea365` on Windows x86-64 and Ubuntu 26.04 x86-64 in WSL 2.
Windows used Win32, Vulkan and WASAPI. WSLg used Wayland and X11 with Mesa Lavapipe and PulseAudio.
Set `VK_DRIVER_FILES=/usr/share/vulkan/icd.d/lvp_icd.json` for the WSL software driver.
Use the [game test commands](../../pascal/std/game/testing.md) and run [Lantern Isles](../../pascal/std/game/isles.md#run-the-example)
with `fpas run main.fpas --` and the listed arguments.

| Check | Expected result | Observed result |
| --- | --- | --- |
| `verify.cmd full` and `sh ./verify full` | Check the workspace, handbook and native SDK. | All 56 projects and seven CTests passed on each system. The workspace passed 2962 tests on Windows and 3008 on WSL. |
| Game and device tests | Run the same suite in development and release modes. | All 73 tests passed in both modes on Win32, Wayland and X11. |
| Installed SDK tests with a window | Build the example outside the repository. Display all four views with a workshop at zoom two. | All eight game SDK tests passed on each backend. |
| Projection and display tests | Match independent polygons at each pixel. Preserve selection through camera movement, zoom and resize. | All 13668 pixel comparisons passed. The two viewports agreed at zoom 1, 2 and 4. |
| Region and footprint tests | Preserve IDs and layers after a reload. Increase each edited region's revision once. | All 1152 combinations of unload order, restore order and grid passed. Negative boundaries and the 4096-cell footprint passed. |
| `--headless` | Select every cell in four views. Place across four regions and remove from another cell. | Both systems reported 484 matching centers, one placement and one removal. |
| `--once` and `--once --zoom --built` | Reuse the same atlas for the map and panel. | All three backends used one upload and one draw call. The isometric view drew 152 sprites at zoom one and 115 with the workshop at zoom two. |
| Interactive X11 window | Switch all four views, edit both maps, zoom, resize and restore. | The example counted two placements and two removals. The restored image matched the original pixels. |
| Win32 input | Switch views with the keyboard and panel. Edit a workshop at zoom two after a resize. | The window scale changed from three to one. The example counted three placements and three removals with one upload. |

### Tile map failure checks

- Outside pixels and viewport margins selected no cell. A rejected or deferred frame kept the previous display.
- A full board refused a load before generating terrain. A snapshot from a different grid failed.
- Both load orders rejected conflicting building parts, including an overlap inside an unloaded region.
- A missing region, an occupied cell and a footprint outside the grid left the layers and revisions unchanged.
- The interactive checks used Win32 messages and a separate X11 display. The Wayland check used automatic single-frame runs.
- The Win32 input check needed more than 15 seconds for the first frame during a parallel build. It passed with a 30-second limit.
- On a cold WSLg start, the audio test ran before the PulseAudio socket was ready. It passed three times after the socket appeared.

## 4.5. Movement and collisions

[`Std.Game.Physics2D`](../../pascal/std/game/physics2d.md) advances an axis-aligned body by one fixed tick.
Use `World.Inspect` to check a spawn. Use `World.Step` to apply gravity and sweep the body against solid tiles and platforms.
One-way platforms support a descent and allow a jump from below.
The [tile layer](../../pascal/std/game/physics2d.md#use-solid-tiles) accepts a board snapshot and the game's surface rules.

The solver orders contacts by exact time, shared face before corner, vertical before horizontal, then platform ID or cell order.
It preserves the free velocity component. Check `Motion.Impacts` for stops and `Motion.Contacts` for the final supporting faces.
The game sets the jump velocity. The renderer selects the sprite, pivot, camera and layer speeds after the simulation step.

### Movement verification

The checks used the working tree based on `c6c41aaba` on Windows x86-64 and Ubuntu 26.04 x86-64 in WSL 2.
Windows used Win32, Vulkan and WASAPI. WSLg used Wayland and X11 with Mesa Lavapipe and PulseAudio.
Set `VK_DRIVER_FILES=/usr/share/vulkan/icd.d/lvp_icd.json` for the WSL software driver.
Use the [game test commands](../../pascal/std/game/testing.md#check-movement-and-collisions).
Run [Night Mail](../../pascal/std/game/jump.md#check-the-automatic-delivery) with `fpas run main.fpas --` and the listed arguments.

| Check | Expected result | Observed result |
| --- | --- | --- |
| `verify.cmd full` and `sh ./verify full` | Rebuild the SDK, check the workspace and run the complete test suite. | All 56 projects and seven CTests passed on each platform. The workspace passed 2985 tests on Windows and 3031 on WSL. |
| Physics tests | Stop at the near face of a wall one unit thick. Slide across tile seams. | All 21 tests passed. At 1000000 units per tick, the body stopped in both directions on both axes. It kept support across region boundaries. |
| [Game and device tests](../../pascal/std/game/testing.md#test-a-native-window) | Run with a window and audio in development and release modes. | All 94 tests passed in both modes on Win32, Wayland and X11. |
| `fpas test --jobs 1 --filter Tests.Native.Game tests/native/native-tests.fpasproj` | Build both examples outside the checkout. Check the public reference and private units. | All nine SDK tests passed with `FPAS_TEST_GAME` set to `yes` on Windows and to `wayland` and `x11` on WSLg. |
| Independent samples | Compare exact entry times and final motion for speeds from −3 to 3 on both axes. | All 4459 cases agreed. The order test also distinguished two fractions whose cross products differ by one. |
| Timed jump | Match every manual step at 30, 60 and 144 frames per second. | Each run landed at (63, 92) on tick 21 and stopped against the right wall. |
| `--jump --headless` | Collect three letters. Change the pivot, zoom and sky speed while checking the boot position. | Each run landed at ticks 56, 110, 171 and 224. The courier stopped at (531, 95). |
| `--jump --once --zoom` | Present the route, submit six live cues and deliver the letters. | The individual Win32, Wayland and X11 runs showed four landings. Each output reported six starts and six completions at 48000 Hz. |
| Interactive X11 window | Pause in the air, resize, restore and resume. | The restored pixels matched the paused image. The courier landed on the first walkway. |
| Win32 input at zoom two | Run right, jump with Space, resize, then return with Left and Up. | The courier collected the first letter at (244, 115). The window scale changed from four to one. The second landing led to the west wall at (133, 143). |

### Movement failure checks

- Invalid extents, duplicate IDs and a start inside a solid returned separate errors. The solver rejected velocity and coordinate overflow.
- A missing region stopped the query. Restoring it and creating a new world allowed the same tick to complete.
- A query over the cell limit stopped before classification. A hexagonal grid failed layer validation.
- The first Wayland run closed before the last audio completion arrived. The automatic run now allows up to one more second for playback.
- Run `--jump --once --zoom` three times in succession on WSLg. Some Wayland and X11 runs received only three of six audio completions before shutdown.
  Some later starts reported `StartupTimeout` and muted all six cues. The last landing stayed at tick 224 and the delivery succeeded.
- For comparison, three runs on a separate X11 display with `xvfb-run -a` used the same executable and WSLg PulseAudio output.
  All six voices finished in each run. Three audio-only runs with silent clips at the same intervals also finished all six voices.
- A separate rapid-start check of the walk from `c6c41aaba` reached the X11 `MapNotify` timeout on the third start.

## 4.6. Navigation

[`Std.Game.Navigation`](../../pascal/std/game/navigation.md) computes reachable cells with Dijkstra's algorithm and minimum-cost routes with A*.
The game sets passability, directed movement costs, a corner rule and a limit on tile reads.
Each legal edge costs at least one point. The distance on the open grid never overestimates the remaining cost.
The search uses logical neighbors and a [stable tie order](../../pascal/std/game/navigation.md#search-order-and-limits).
Both results track the regions read by the query. A changed obstacle can invalidate a route even when the obstacle lies outside its steps.

The [Lantern Isles traveler](../../pascal/std/game/travel.md) uses one board per topology.
Panning, zooming and changing the projection preserve the selected route. A fence changes the board and triggers a new search.

### Navigation verification

The checks used the working tree based on `bea89f329` on Windows x86-64 and Ubuntu 26.04 x86-64 in WSL 2.
Windows used Win32, Vulkan and WASAPI. WSLg used Wayland and X11 with Mesa Lavapipe and PulseAudio.
Set `VK_DRIVER_FILES=/usr/share/vulkan/icd.d/lvp_icd.json` for the WSL software driver.
Use the [navigation test commands](../../pascal/std/game/testing.md#check-navigation).
Run [Lantern Isles](../../pascal/std/game/travel.md#run-the-example) with `fpas run main.fpas --` and the listed arguments.

| Check | Expected result | Observed result |
| --- | --- | --- |
| `verify.cmd full` and `sh ./verify full` | Rebuild the SDK, check the workspace and run the complete test suite. | All 56 projects and seven CTests passed on each platform. The workspace passed 3004 tests on Windows and 3050 on WSL. |
| Navigation tests | Check ties, obstacles, missing regions, directed costs and all corner rules. | All 18 tests passed on both systems. Route and range costs matched repeated edge relaxation for all 750 destinations. |
| [`fpas run detour.fpas`](../../pascal/std/game/navigation.md#try-a-detour) | Change the price of a cell outside the route. Detect the stale route and find a cheaper one. | Both systems reported five cells in range. The cost fell from four to two. |
| Large search | Reach the opposite corner of a 256 × 256 axial map within 510 steps. | The range included all 65536 cells across 64 regions. The A* route cost 510. |
| Worker snapshots | Change a region after sending two queries. Reject the old route and range. | Both checks rejected the old results. A separate test rejected different contents with the same revision. |
| `--travel --headless` | Compare all 484 movement decisions with the displayed markers. Keep the route through camera changes. | All decisions agreed, including 158 reachable destinations. The seven-step route cost nine points and left three. |
| [Game and device tests](../../pascal/std/game/testing.md#test-a-native-window) | Run with a window and audio in development and release modes. | All 112 tests passed in both modes on Win32, Wayland and X11. |
| `fpas test --jobs 1 --filter Tests.Native.Game tests/native/native-tests.fpasproj` | Build the examples outside the checkout. Check the SDK reference and private units. | All ten tests passed in both modes with `FPAS_TEST_GAME` set to `yes` on Windows and to `wayland` and `x11` on WSLg. |
| `--travel --once --zoom` | Present the initial route in all four views on each backend. | Each view started at (−2, −2) with twelve points. Each frame used one atlas upload and one draw call. |
| `--travel` on Win32 | Pan, zoom, switch views, move, restore the budget and resize. | The move on the square island cost nine points. The traveler on the hexagonal island took six steps for nine points. Each frame used one draw call. |
| `--travel --x11` on a separate Xvfb display | Block one road. Block the goal. Reopen the road and goal, move and try to return. | The detour cost eleven points instead of nine. The blocked goal cost nothing. The direct trip left three points. The return trip exceeded that budget. |

### Navigation failure checks

- A blocked start, a negative budget, an invalid read limit and a nonpositive edge cost each produced a distinct error.
  A missing region or an exhausted read limit stopped the search without a partial result.
- The first release run of the X11 SDK tests on WSLg reached the `MapNotify` timeout.
  Repeat `--x11 --once --zoom` in all four views with `--built` and then with `--travel`. Run the sequence three times.
  Four of 24 starts exceeded the original three seconds. One measured reply arrived after 4282 ms.
- The [X11 backend](../../pascal/std/ui/window/x11.md) now allows eight seconds on XWayland and three seconds on other X11 servers.
  All 24 starts succeeded with these limits.

## 4.7. Game UI

[`Std.Game.Ui`](../../pascal/std/game/ui.md) draws a heads-up display (HUD), controls, menus, tooltips and dialogs.
The [desktop loop](../../pascal/std/game/desktop.md#connect-game-controls) appends the controls after the scene in the same window.
One bitmap atlas provides text, fallback characters and solid colors. Text measurement and drawing share the same advances.
Each control uses the visible intersection of its ancestors. Pan and zoom affect only the world.

An [MVU session](../../pascal/std/game/ui-input.md) handles focus, selection, scrolling, pointer capture and modal input.
Only a successful presentation replaces the layout for input. A captured gesture stays with its control until release or cancellation.
The world receives unconsumed events. Accepted commands enter the simulation in event order.
Hovering, scrolling and opening a panel require no turn. Only a [pause dialog](../../pascal/std/game/ui-input.md#pause-with-a-dialog) stops the real-time clock.

### Game UI verification

The checks used the working tree based on `5afa26fa9` on Windows x86-64 and Ubuntu 26.04 x86-64 in WSL 2.
Windows used Win32, Vulkan and WASAPI. WSLg used Wayland and X11 with Mesa Lavapipe and PulseAudio.
Set `VK_DRIVER_FILES=/usr/share/vulkan/icd.d/lvp_icd.json` for the WSL software driver.
Use the [UI tests](../../pascal/std/game/testing.md#check-game-controls) and [native window commands](../../pascal/std/game/testing.md#test-a-native-window).
Run [Harbor Lights](../../pascal/std/game/harbor.md#run-the-example) with `fpas run main.fpas --` and the listed arguments.

| Check | Expected result | Observed result |
| --- | --- | --- |
| [Button program](../../pascal/std/game/ui.md#try-a-button-without-a-window) | Draw a five-letter button and activate it with a scaled pointer. | The HUD used seven sprites and printed `Open the guide`. |
| `verify.cmd full` and `sh ./verify full` | Rebuild the SDK. Check every project, documentation example and workspace test. | All 56 projects and seven CTests passed on both systems. Windows passed 3037 workspace tests. WSL passed 3083. |
| UI tests | Compare the layout, font, clips and input with the displayed frame. | All 28 tests passed on Win32, Wayland and X11. All 38318 points matched the expected target and row. |
| [Game and device tests](../../pascal/std/game/testing.md#test-a-native-window) | Run with a window and audio in development and release modes. | All 140 tests passed in both modes on Win32, Wayland and X11. The [silent probes](../../pascal/std/audio/examples.md#play-on-a-device) reported 48000 Hz stereo on both systems. |
| `fpas test --jobs 1 --filter Tests.Native.Game tests/native/native-tests.fpasproj` | Check the public reference and private units. Build each example outside the checkout. | All 12 tests passed in both modes with `FPAS_TEST_GAME` set to `yes`, `wayland` and `x11`. |
| `--once --turns` and `--once --guide` | Show the chart with controls and then with a modal guide in a separate window. | Each backend displayed both views with two uploads and two draw calls. The idle turn stayed at step zero. |
| `--headless` | Open a guide over a cell. Cancel a drag and reject a wrong crate before the six deliveries. | Both systems recorded six turns, six deliveries and zero chart clicks. |
| `--headless` with simulated elapsed time | Block chart clicks and zoom during a dialog. Confirm the delivery with Tab and Enter. | Three ticks passed before confirmation. Tick four recorded one delivery. Focus returned to the dispatch button. |
| `--turns` on Win32 | Cancel a drag, confirm a shipment, resize, drop another crate, zoom and use the guide and list. | Four UI commands delivered two crates, zoomed and selected Sun Cape. The chart received no click. The scale changed from three to one. |
| Paired commands on Win32 | Send two zoom clicks. Pair one zoom click with the Z key in both orders. | Each pair advanced exactly one step. The three pairs preserved the zoom and took the game from step four to step seven. |
| `--turns --x11` on a separate Xvfb display | Cancel a drag, drop two crates, select an island, reject wrong cargo and resize. | Two UI commands and one chart click took three steps. The list and chart selected the same island. The frame used two draw calls. |
| `--turns --x11` with all six orders | Complete every order, then confirm **New voyage**. | All six crates appeared on the piers. Step seven restored all six to the hold. The chart received no click. |
| [Keyboard voyage](../../pascal/std/game/harbor.md#complete-a-voyage-with-the-keyboard) in release mode | Select both other islands and confirm all six shipments without a pointer. | Eight ordered actions took eight turns. All three ports received two crates. The chart received no click. |
| `--turns --guide --x11` in release mode | Drag the scroll handle outside the panel. Go back to the top and repeat after resizing. | The first and restored images matched byte for byte. The guide showed the last lines at both sizes. No game action or step occurred. |
| `--guide --x11` with live ticks | Scroll the guide, block chart input, close the guide and confirm one order with the keyboard. | The clock advanced through both dialogs. One command delivered one crate. The chart received no click and kept zoom one. |

### Game UI failure checks

- A duplicate atlas name fails before opening a window. An invalid dialog returns `Controls(InvalidDialog)`.
  A second run in the same process displayed five controls at step zero.
- A deferred resize and a mismatched report kept the previous hit targets.
  A changed list row, a removed source, focus loss and overflow each cancelled capture without an action.
- A frame with 16384 visible glyphs succeeded. One more glyph returned `TooLarge` without publishing a partial overlay.
- Pressing a scroll bar over a menu entry must never confirm the entry. The handle kept capture outside the menu.
  The full-height drag reached the last row. A click at the top returned to the first row without sending a command.

## 4.8. Reference scenarios

The three playable prototypes use the shared units. Each example supplies its own rules and original assets.

| Scenario | Playable sequence | Acceptance |
| --- | --- | --- |
| [Night Mail](../../pascal/std/game/jump.md) | Run and jump between platforms. Follow the courier past repeating parallax layers. Open the pause menu. | The camera reverses without seams. Each footstep plays once. The HUD stays fixed. |
| [Beacon Watch](../../pascal/std/game/missions.md#patrol-the-cities) | Select the scout on a hex map. Show its range, move it to a city and end the turn from the panel. | Both hex orientations give the same cost and route. An idle turn consumes no moves. |
| [Lamp Relay](../../pascal/std/game/missions.md#deliver-the-lamps) | Place a workshop on a square map. Send a carrier across a region boundary. Inspect stock in the panel. | Orthogonal and isometric views agree on placement, delivery and inventory. |

### Save and resume

The [checkpoint](../../pascal/std/game.md#save-a-step) contains the committed step, model, pause, held keys and ordered future actions.
The model holds the random state. Each action keeps its target step, sequence number and key change.
The [mission programs](../../pascal/std/game/missions-save.md) store versioned JSON and rebuild the route from the island.
The host creates new device resources. It never sends historical actions to the audio device.

### Scenario verification

The checks used the working tree based on `c8f0670db` on Windows x86-64 and Ubuntu 26.04 x86-64 in WSL 2.
Windows used Win32, Vulkan and WASAPI. WSLg used Wayland and X11 with Mesa Lavapipe and PulseAudio.
Set `VK_DRIVER_FILES=/usr/share/vulkan/icd.d/lvp_icd.json` for the WSL software driver.
Use the [replay commands](../../pascal/std/game/testing.md#check-the-reference-scenarios) and [device tests](../../pascal/std/game/testing.md#test-a-native-window).

| Check | Expected result | Observed result |
| --- | --- | --- |
| `verify.cmd full` and `sh ./verify full` | Rebuild the SDK. Check every project, documentation example and workspace test. | Both systems passed all 56 project checks and seven CTests. Windows passed 3048 workspace tests. WSL passed 3094. |
| [Native game tests](../../pascal/std/game/testing.md#test-a-native-window) | Exercise the host with real windows, rendering and audio in development and release modes. | All 147 tests passed in both modes on Win32, Wayland and X11. |
| `fpas test --jobs 1 --filter Tests.Native.Game tests/native/native-tests.fpasproj` | Build portable examples and check the SDK reference. Load the two files with sound enabled and disabled. | All 13 tests passed in both modes on each of the three window backends. |
| [Night Mail replay](../../pascal/std/game/jump.md#check-the-automatic-delivery) | Reverse the camera at both zoom levels. Keep all four strips continuous and the HUD fixed. | The courier landed on ticks 56, 110, 171 and 224. Six contacts reached the live cursor once. History produced no playback. |
| [Beacon Watch](../../pascal/std/game/missions.md#replay-the-orders) | Compare both hex orientations and spend the same movement points. | Two visits cost nine and eight points. The sixth step started turn three with twelve points. |
| [Lamp Relay](../../pascal/std/game/missions.md#replay-the-orders) | Keep six lamps across the three inventories. Switch views in transit. | The two loads crossed on ticks 11 and 33. At tick 43 the depot held four lamps and the workshop held two. |
| Timed and manual replays | Pause, delay a pass, clear held input and process two actions together. | Each checkpoint and effect sequence matched at 30, 60 and 144 simulated display frames per second. |
| Worker order | Delay each route job in turn. Keep the owner available for drawing. | One result allowed a redraw with no step or deadline. Both results committed in sequence order at step one. |
| [File exchange](../../pascal/std/game/missions-save.md#compare-a-resumed-run) | Resume steps 4 and 8 on the other platform. Play only new effects. | The checkpoints and final files matched byte for byte in both directions. The resumed games produced three and five live cues. |
| Additional checkpoint comparison | Restore every step of the three traces. Compare all remaining steps and ordered effects. | Each system matched 36585 courier steps after 271 in-memory restores. The island programs matched 5184 steps after 232 JSON round trips. |
| X11 with Openbox on a separate Xvfb display | Pause a live shipment and close the window. Resume the file and finish the trip. | The reopened menu showed six of twenty travel ticks. Two lamps reached the depot. Four stayed in the workshop. |
| Win32 panel and map | Select a scout, pause, close and load. Dismiss the menu and switch projection with another action pending. | The saved action and view switch shared step two. A map click cost nine points. The end button started turn two at step four. |
| X11 controls in release mode | Restart a paused jump. Switch views in both missions and finish the route or delivery. | The courier returned to (160, 143). Two map clicks reached the cities. Four shipments delivered all six lamps. |
| Silent turns and paused real time | Wait without periodic presentation or output. | After the first frame, 144 passes requested no redraw or deadline. Each 125 ms audio interval had zero commands, mixed frames and blocks. |

### Measurements for the three scenarios

Build the examples with `fpas build --release` using the installed SDK.
Run Night Mail with `--jump --once --zoom`, Beacon Watch with `--once --flat` and Lamp Relay with `--once --grid`.
The following samples show one run per backend. Timing varies with the system load.
The [desktop counters](../../pascal/std/game/desktop.md#inspect-the-result) measure the owner separately from presentation and sound.

| Win32 run | Steps | Single ticks | Longest single tick | Total update time | Total draw time | Peak sprites / draws | Peak queued actions / voices |
| --- | --- | --- | --- | --- | --- | --- | --- |
| Night Mail | 270 | 231 | 9.86 ms | 60.82 ms | 434.48 ms | 32 / 5 | 11 / 1 |
| Beacon Watch | 6 | 6 | 3.06 ms | 6.68 ms | 90.34 ms | 433 / 2 | 7 / 6 |
| Lamp Relay | 50 | 50 | 0.71 ms | 6.64 ms | 211.75 ms | 375 / 2 | 5 / 2 |

Night Mail took 270 ticks on each backend. Wayland measured 266 single ticks and X11 measured 268.
The owner spent 55.18 ms on updates and 4165.65 ms in drawing on Wayland.
X11 measured 69.01 ms and 1717.53 ms respectively. The draw interval includes waits in the software driver.
The WSL results do not measure performance on a physical GPU.
The live runs reported zero peak tick debt. The delayed replays verified that the host carried excess ticks into later passes.

All three backends played six, six and seven cues in the respective scenarios at 48000 Hz.
The examples use buffered clips without a file decoder.
WASAPI reported a 1056-frame buffer and a 480-frame period. PulseAudio reported 3072 and 512 frames.
These sizes describe the stream. The tests did not measure latency at the speakers.

### Rejected scenario inputs

- The missions tried all 121 cells. Unreachable moves left the budget unchanged. A workshop with a blocked exit produced no route.
- Repeated dispatches during a trip or after the last lamp left the inventory and random state unchanged.
- The reader rejected a wrong island, unknown version, truncated input, invalid stock and duplicate actions.
- Host capture returned `None` with a required worker outstanding. A failed save callback returned `SaveFailed`.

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
