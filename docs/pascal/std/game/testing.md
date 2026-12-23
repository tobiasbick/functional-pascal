# Verify game sessions and hosts

Run these commands from the repository root with the [published SDK](../../program-structure/bootstrap.md).
Use `bin/fpas.exe` on Windows. The default tests need no window, graphics driver or sound device.

```sh
bin/fpas test tests/fpas/std/game-tests.fpasproj
bin/fpas test --release tests/fpas/std/game-tests.fpasproj
bin/fpas test --filter Tests.Native.Game tests/native/native-tests.fpasproj
```

The [workspace](../../../../fpas.workspace) includes the [game tests](../../../../tests/fpas/std/game-tests.fpasproj)
and the [native SDK tests](../../../../tests/native/native-tests.fpasproj).

| Test source | Checks |
| --- | --- |
| [Counter](../../../../tests/fpas/std/game/counter.fpas) | Shared model that counts steps, reports both snapshots and echoes the action values |
| [Timing](../../../../tests/fpas/std/game/loop/timing.fpas) | Default 20 Hz, catch-up limit, persistent overload, fractional ticks, irregular intervals and overflow before multiplication |
| [Clock](../../../../tests/fpas/std/game/loop/clock.fpas) | Native and simulated readings, pause, suspension, backward samples, manual steps and retained debt |
| [Queue](../../../../tests/fpas/std/game/queue.fpas) | Full and duplicate rejection, 64-bit ordering, independent copies, slot reuse and effect order across updates |
| [Keys](../../../../tests/fpas/std/game/keys.fpas) | Short taps, repeated presses, ignored keys, ordered focus loss and rejected input |
| [Turns](../../../../tests/fpas/std/game/turns.fpas) | Orders, repeated views, rejection of timed calls and explicit transfer of control |
| [Replay](../../../../tests/fpas/std/game/replay.fpas) | Exact manual steps and comparison at three simulated display rates |
| [Checkpoints](../../../../tests/fpas/std/game/loop/checkpoint.fpas) | Ordered future input, held keys, independent copies, restored timing, malformed queues and step overflow |
| [Idle sessions](../../../../tests/fpas/std/game/loop/idle.fpas) | Paused and turn-based passes without periodic frames, deadlines or mixer work |
| [Host](../../../../tests/fpas/std/game/host.fpas) | Idle turns, frame requests, pause, suspension, deadlines, tick debt, one-time effects and shutdown |
| [Deferred work](../../../../tests/fpas/std/game/work.fpas) | Reverse completion order, owner wake, replacement, cancellation and closed admission |
| [Capacity](../../../../tests/fpas/std/game/capacity.fpas) | A game job waits while a decoder and simulated output play a WAV file in the same scope |
| [Animation](../../../../tests/fpas/std/game/presentation/animation.fpas) | Repeating and one-shot poses, catch-up, duration overflow and invalid rectangles |
| [Camera](../../../../tests/fpas/std/game/presentation/camera.fpas) | Both edges of a world pixel at all 64 zoom levels, negative positions, resize and margins |
| [Scene](../../../../tests/fpas/std/game/presentation/scene.fpas) | Tall sprites, mirror sampling, overlapping actors, split buildings, stable IDs, HUD input, deferred frames and command limits |
| [Scrolling](../../../../tests/fpas/std/game/presentation/scrolling.fpas) | Exactly one copy per visible pixel during reversal, negative motion, zoom and cropping on both axes |
| [Turn display](../../../../tests/fpas/std/game/presentation/turns.fpas) | Paused, skipped and completed moves, movement points, queued orders and the final idle wait |
| [Sound](../../../../tests/fpas/std/game/presentation/sound.fpas) | Offline pan and gain, music, distance, stable ties, nearby limits and reserved capacity |
| [Cells](../../../../tests/fpas/std/game/tilemap/cells.fpas) | Stable IDs, signed limits, ordered neighbors and distances |
| [Projection](../../../../tests/fpas/std/game/tilemap/projection.fpas) | Routes across views, cell centers, shared edges and vertices, outer corners and an independent polygon check for each pixel |
| [Displayed map](../../../../tests/fpas/std/game/tilemap/display.fpas) | Cropping, margins, camera movement, zoom, resize, deferred frames and invalid projections |
| [Regions](../../../../tests/fpas/std/game/tilemap/regions.fpas) | Negative coordinates, clipped generation, capacity, layer revisions, snapshots and load order |
| [Footprints](../../../../tests/fpas/std/game/tilemap/footprints.fpas) | Placement and removal, conflicting snapshots, all 24 unload and 24 restore orders across four regions, and the 4096-cell limit |
| [Movement](../../../../tests/fpas/std/game/physics2d/movement.fpas) | Gravity, rest, jumping, ceilings, one-way platforms, ledges, invalid boxes and initial overlap |
| [Swept contacts](../../../../tests/fpas/std/game/physics2d/sweep.fpas) | Thin walls, diagonal crossings, sliding, simultaneous faces and seams |
| [Numeric limits](../../../../tests/fpas/std/game/physics2d/limits.fpas) | Signed extremes, exact order of close hits and overflow errors |
| [Collision tiles](../../../../tests/fpas/std/game/physics2d/tiles.fpas) | Tile and region boundaries, layer rules, snapshots, missing data and cell budget |
| [Independent samples](../../../../tests/fpas/std/game/physics2d/reference.fpas) | Compare entry times, displacements, velocities and contacts in 4459 cases |
| [Jump replay](../../../../tests/fpas/std/game/physics2d/replay.fpas) | Compare all 60 ticks of each timed jump with manual steps |
| [Navigation fixtures](../../../../tests/fpas/std/game/navigation/fixtures.fpas) | Generate small boards, set terrain costs and check every edge against actual travel |
| [Paths](../../../../tests/fpas/std/game/navigation/paths.fpas) | Resolve ties, cross regions, check one-way edges and distinguish obstacles from disconnected goals |
| [Corner rules](../../../../tests/fpas/std/game/navigation/diagonals.fpas) | Check four corner policies, side cell reads and axial edges |
| [Search limits](../../../../tests/fpas/std/game/navigation/limits.fpas) | Check errors, signed extremes, large totals, sparse maps and the full default read budget |
| [Route dependencies](../../../../tests/fpas/std/game/navigation/regions.fpas) | Invalidate changes to inspected regions, including shortcuts and divergent snapshots with the same revision |
| [Navigation workers](../../../../tests/fpas/std/game/navigation/workers.fpas) | Run two queries on separate threads. Reject both results after a map edit. |
| [Reference costs](../../../../tests/fpas/std/game/navigation/reference.fpas) | Compare A* and the movement range with repeated edge relaxation for 750 destinations |
| [UI fixtures](../../../../tests/fpas/std/game/ui/fixtures.fpas) | Shared view, controls, presentation reports and input edges |
| [Layout](../../../../tests/fpas/std/game/ui/layout.fpas) | Anchors, row and column flow, clipping, deferred resize, invalid trees and control limits |
| [Bitmap text](../../../../tests/fpas/std/game/ui/font.fpas) | Printable characters, fallback, line breaks, scale, camera independence, HUD order and the visible sprite limit |
| [Pointer](../../../../tests/fpas/std/game/ui/pointer.fpas) | Frontmost target, tooltip bounds, capture, slot and world drops, focus loss and cancellation |
| [Scrolling](../../../../tests/fpas/std/game/ui/scroll.fpas) | Fractional wheel input, scroll handles, nested controls, keyboard movement, map selection and changed rows |
| [Control picking](../../../../tests/fpas/std/game/ui/picking.fpas) | Compare 38318 points with a clipped menu and scroll bar in a cropped view and at 16 scales |
| [Dialogs](../../../../tests/fpas/std/game/ui/modal.fpas) | Focus order and restoration, blocked input, pending transitions and press ownership |
| [Game commands](../../../../tests/fpas/std/game/ui/dispatch.fpas) | Local changes at step zero, a rejected drop and two ordered commands on one step |
| [UI window](../../../../tests/fpas/std/game/ui/desktop.fpas) | Atlas name conflicts, invalid modal state, pause on startup and a restored pause |
| [Desktop](../../../../tests/fpas/std/game/desktop.fpas) | Save on exit, restart, failed writes, wake, upload lifetime, draw order, playback and measurements |
| [SDK](../../../../tests/native/game/sdk.fpas) | Private implementation units, private session fields, public reference and a standalone [example](../../../../examples/std/game/replay.fpas) |
| [Portable example](../../../../tests/native/game/courier.fpas) | Copy Night Mail to an empty directory. Build with the installed SDK and check the walk and the delivery. Optionally display the jump course. |
| [Portable maps](../../../../tests/native/game/isles.fpas) | Build Lantern Isles outside the checkout. Check 484 centers, a workshop and 484 movement decisions. Optionally display each view in both modes. |
| [Portable controls](../../../../tests/native/game/harbor.fpas) | Build Harbor Lights outside the checkout. Check six turn deliveries and a real-time confirmation. Optionally display each mode. |
| [Portable missions](../../../../tests/native/game/missions.fpas) | Build both island missions with the installed SDK. Resume each from a file, check errors and optionally show the restored games. |

## Compare replays

1. Queue nine actions, including a press and release for the same tick, a held movement key and focus loss.
2. Supply three seconds of active monotonic time at 30, 60 and 144 display frames per second.
   Pause for another 12 seconds. Skip display updates between 1.5 and 2.25 seconds of active time.
3. For each timed pass, run the same number of manual steps on a separate session.
   Compare the effect step, sequence and value for every update. Each update includes the complete model in a checkpoint effect.
4. Compare the model, held keys, step number and pending count after each pass.
   Check the view twice. Catch-up must preserve the order of the effects.
5. Expect 60 steps, position 30, three taps and no pending actions.
   A separate run calls `Step` 1,000 times without a clock or view. Expect 1,000 checkpoints and three cues.

The simulated display rates test the scheduling policy.
The [Night Mail comparison](courier.md#compare-the-replay) checks 256 timed steps and 64 alternating contacts in both directions.
Only the live cursor releases the effects.

## Check movement and collisions

```sh
bin/fpas test --filter Tests.Fpas.Std.Game.Physics2D tests/fpas/std/game-tests.fpasproj
bin/fpas run examples/std/game/courier/main.fpas -- --jump --headless
```

1. Check a wall one unit thick at a speed of 1000000 units per tick. The near face must stop the body.
2. Compare the solver with an independent sample between every two possible crossing times for speeds from −3 to 3.
   Include the instant at the end of the tick. A corner that the body leaves must stay free.
3. Replay the same jump at 30, 60 and 144 frames per second. Expect a landing at (63, 92) on tick 21.
4. Compare the [four delivery landings](jump.md#check-the-automatic-delivery) with manual steps.
   Change the sprite pivot, sky speed and zoom and check the projected boot position at each frame.

## Check navigation

```sh
bin/fpas test --filter Tests.Fpas.Std.Game.Navigation tests/fpas/std/game-tests.fpasproj
bin/fpas run examples/std/game/isles/main.fpas -- --travel --headless
```

1. Compare [routes and ranges](navigation.md) with repeated edge relaxation on five 5 × 5 maps.
   For each map, use four neighbors, six axial neighbors and eight neighbors with each of the four diagonal policies.
   Check every destination. Verify the cost of each route step separately.
2. Load two copies of a board in opposite orders. Check equal-cost routes and the order of the range entries.
3. Give two workers the same snapshot. Block a cell before accepting their results.
   Both results must fail `IsCurrent` on the changed board and pass on the original snapshot.
4. Load 64 regions on a 256 × 256 axial grid. From (0, 0), spend up to 510 points at one point per step.
   The range must include all 65536 cells. A* must reach (255, 255) in 510 steps.
5. Check the [four travel views](travel.md#check-the-result). Compare the price on each marker with the points paid for the move.
   A pan, a zoom and a change of projection must preserve the route.

## Check game controls

```sh
bin/fpas test --filter Tests.Fpas.Std.Game.Ui tests/fpas/std/game-tests.fpasproj
bin/fpas run examples/std/game/harbor/main.fpas -- --headless
bin/fpas test --filter Tests.Native.Game.Harbor tests/native/native-tests.fpasproj
```

1. Send a press and a release to a button above a map cell. Only the button must react.
   Defer a resize. The old layout must keep its targets until the new viewport reaches the screen.
2. Drag a crate across the map. Cancel with Escape and repeat with focus loss. Expect no transfer or chart input.
   Check the drop slot and the projected map cell separately.
3. Scroll inside a dialog. Use Tab and Shift+Tab. Check that the focus stays in the dialog and returns to the opener.
4. Compare the [two replay results](harbor.md#check-the-result). A live dialog must allow three ticks before the confirmation.
   The same local interaction in turn mode must take no turn.

## Check the reference scenarios

```sh
bin/fpas run examples/std/game/courier/main.fpas -- --jump --headless
bin/fpas run examples/std/game/isles/watch.fpas -- --headless
bin/fpas run examples/std/game/isles/relay.fpas -- --headless
```

1. Compare manual steps with 30, 60 and 144 simulated display frames per second.
   Check pause, focus loss, same-step input and a delayed pass in each trace.
2. Check both zoom levels of the [delivery route](jump.md#check-the-automatic-delivery).
   Six live cues must reach the cursor once. Repeating the batch or processing history must return no cues.
3. Compare the [two island missions](missions.md#replay-the-orders) in both projections.
   Try every cell and check panel input after a view change.
4. Hold back each route job in turn. The first report must allow a redraw without committing the step.
   The second report must release both actions in sequence order at the same step.
5. [Resume the files](missions-save.md#compare-a-resumed-run) and compare the remaining effects and state after each step.
   Reject the wrong mission, truncated data, invalid fields, duplicate input and an unwritable destination.
6. Pump 144 idle passes after the initial frame. Expect no tick, deadline, effect or redraw.
   With a device, measure each idle mode for another 125 ms. Expect zero commands, mixed frames and blocks.

For an [extended checkpoint comparison](../../../future/game/engine.md#scenario-verification), include the initial and final steps.
At each boundary, copy the session, pause the copy and [restore its checkpoint](../game.md#save-a-step).
Verify that `Step` rejects the pause. Resume the copy and compare every remaining state and effect with the uninterrupted run.
For each island projection, repeat the comparison with an active and a paused JSON checkpoint.
Start the loader in the other projection to check that the file selects the saved view.

## Test a native window

Set `FPAS_TEST_GAME=yes` to run the [desktop tests](../../../../tests/fpas/std/game/desktop.fpas) with the default window backend.
On Linux, set it to `wayland` or `x11` to test that backend explicitly.
These tests open temporary windows and require Vulkan.
Add `FPAS_TEST_AUDIO=yes` to test a real output with a silent clip, a quiet moving cue and the resumed mission bells.
Run device cases one at a time to keep their windows and audio sessions separate.

On Windows, run these commands in a new PowerShell session.

```powershell
$env:FPAS_TEST_GAME = 'yes'
$env:FPAS_TEST_AUDIO = 'yes'
bin/fpas.exe test --jobs 1 tests/fpas/std/game-tests.fpasproj
bin/fpas.exe test --jobs 1 --release tests/fpas/std/game-tests.fpasproj
bin/fpas.exe test --jobs 1 --filter Tests.Native.Game tests/native/native-tests.fpasproj
```

On Linux or WSL, use the Linux SDK in a checkout on the Linux filesystem.
If you use the default WSLg PulseAudio output, wait until `test -S /mnt/wslg/PulseServer` succeeds in the same session.
The map tests only need `FPAS_TEST_GAME`.

```sh
FPAS_TEST_GAME=wayland FPAS_TEST_AUDIO=yes bin/fpas test --jobs 1 tests/fpas/std/game-tests.fpasproj
FPAS_TEST_GAME=x11 FPAS_TEST_AUDIO=yes bin/fpas test --jobs 1 tests/fpas/std/game-tests.fpasproj
FPAS_TEST_GAME=wayland FPAS_TEST_AUDIO=yes bin/fpas test --jobs 1 --filter Tests.Native.Game tests/native/native-tests.fpasproj
FPAS_TEST_GAME=x11 FPAS_TEST_AUDIO=yes bin/fpas test --jobs 1 --filter Tests.Native.Game tests/native/native-tests.fpasproj
```

Repeat with `test --release` for the optimized build.

| Case | Expected result |
| --- | --- |
| Invalid camera while a job waits | Report `Scene(InvalidCamera)`, settle the job and allow another window in the same process. |
| Invalid UI dialog | Report `Controls(InvalidDialog)`. Reopen the window, upload one atlas and show five controls at step zero. |
| [Harbor Lights](harbor.md) with `--once --turns` and `--once --guide` | Show the chart and hold, then the guide in a separate run. Expect two uploads and two draw calls in each run. |
| Idle window | Wait without a deadline. Accept a worker wake and commit a historical step followed by a live step. |
| Missing endpoint | Record `NoOutput`, mute the live cue and reach the same model at step 2. |
| Invalid request and missing WAV file | Record both failures. The valid clip starts and ends once. |
| Two renderers with the same assets | Upload both images on each renderer. Draw four overlapping sprites in three calls. Check the displayed HUD. |
| Three-command limit | Reject the four visible sprites with `Scene(CommandLimit(3))`. |
| Full command limit | Repeat one pixel across a 128 by 128 grid. Expect 16384 sprites in one draw and 1048576 geometry bytes. |
| Animated turn with two nearby effects | Submit one voice and adjust it while it plays. Count one omitted cue. Keep both uploads across frames. |
| [Lantern Isles](isles.md#check-the-result) with `--once --built --zoom` | Select the camera target in each of the four views. Expect one workshop, one atlas upload and one draw call. |
| [Travel mode](travel.md) with `--once --travel --zoom` | Check the initial traveler at (−2, −2) with twelve points. Expect one atlas upload and one draw call in each view. |
| [Night Mail delivery](jump.md) with `--jump --once --zoom --mute` | Deliver all three letters. Expect position (531, 95), four landings, six muted contacts and four uploads. |
| [Saved patrol and delivery](missions-save.md#compare-a-resumed-run) with `--once --mute --load` | Expect two uploads and two draw calls in each run. Count three muted cues for the patrol and five for the delivery. |
| Same checkpoints with `FPAS_TEST_AUDIO=yes` | All three and five new cues finish before the deadline. Expect no active voice, error or timeout on exit. |
| Saved application pause | Open the pause dialog before the first tick. Expect no effect, simulation step or tick sample. |

Run [Night Mail](courier.md#choose-a-run) with `--once` to check the selected output and sample rate.
Use `--turns --mute` for an input check. Press Enter eight times, resize the window, press R twice and close with Esc.
Expect position 176 and two muted contacts. The number of frames can vary.
Run `--animate --zoom --mute` and `--skip --mute` separately. Both runs must finish at step 1 and position 162.
Resize a paused window and restore its size. Check that the pose, world position and contact count stay the same.

[Game sessions](../game.md) · [Host](host.md) · [Desktop](desktop.md) · [Presentation results](../../../future/game/engine.md#presentation-verification) · [Tile map results](../../../future/game/engine.md#tile-map-verification) · [Movement results](../../../future/game/engine.md#movement-verification) · [Navigation results](../../../future/game/engine.md#navigation-verification) · [Game UI results](../../../future/game/engine.md#game-ui-verification) · [Scenario results](../../../future/game/engine.md#scenario-verification)
