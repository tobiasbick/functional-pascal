# Verify game sessions and hosts

Run these commands from the repository root with the [published SDK](../../program-structure/build/bootstrap.md).
Use `bin/fpas.exe` on Windows. The default tests need no window, graphics driver or sound device.

```sh
bin/fpas test tests/fpas/std/game-tests.fpasproj
bin/fpas test --release tests/fpas/std/game-tests.fpasproj
bin/fpas test --filter Tests.Native.Game tests/native/native-tests.fpasproj
```

The [workspace](../../../../fpas.workspace) includes the [game tests](../../../../tests/fpas/std/game-tests.fpasproj)
and the [native SDK tests](../../../../tests/native/native-tests.fpasproj).

| Test sources | Checks |
| --- | --- |
| [Counter](../../../../tests/fpas/std/game/counter.fpas) · [Timing](../../../../tests/fpas/std/game/loop/timing.fpas) · [Clock](../../../../tests/fpas/std/game/loop/clock.fpas) | 20 Hz updates, catch-up limits, clock changes, pause, suspension, retained debt and overflow |
| [Queue](../../../../tests/fpas/std/game/queue.fpas) · [Keys](../../../../tests/fpas/std/game/keys.fpas) · [Turns](../../../../tests/fpas/std/game/turns.fpas) | 64-bit action order, slot reuse, focus loss and explicit turns |
| [Replay](../../../../tests/fpas/std/game/replay.fpas) · [Checkpoints](../../../../tests/fpas/std/game/loop/checkpoint.fpas) · [Idle sessions](../../../../tests/fpas/std/game/loop/idle.fpas) | Manual and timed steps, queue restoration, invalid checkpoints and idle passes |
| [Host](../../../../tests/fpas/std/game/host.fpas) · [Deferred work](../../../../tests/fpas/std/game/work.fpas) · [Capacity](../../../../tests/fpas/std/game/capacity.fpas) | Owner wakeups, completion order, replacement, cancellation and worker capacity during audio playback |
| [Animation](../../../../tests/fpas/std/game/presentation/animation.fpas) · [Camera](../../../../tests/fpas/std/game/presentation/camera.fpas) | Pose duration and overflow, world bounds, resize and all 64 zoom levels |
| [Effects](../../../../tests/fpas/std/game/presentation/effects.fpas) | Bloom symmetry, thresholds, row padding and transparent emitters |
| [Scene](../../../../tests/fpas/std/game/presentation/scene.fpas) · [Scrolling](../../../../tests/fpas/std/game/presentation/scrolling.fpas) · [Turn display](../../../../tests/fpas/std/game/presentation/turns.fpas) | Draw order, clipping, command limits, scrolling in both directions and turn animation |
| [Sound](../../../../tests/fpas/std/game/presentation/sound.fpas) | Pan, gain, distance, stable ties and reserved mixer capacity |
| [Cells](../../../../tests/fpas/std/game/tilemap/cells.fpas) · [Projection](../../../../tests/fpas/std/game/tilemap/projection.fpas) · [Displayed map](../../../../tests/fpas/std/game/tilemap/display.fpas) | Signed coordinates, neighbor order, independent pixel picking, viewport changes and deferred frames |
| [Regions](../../../../tests/fpas/std/game/tilemap/regions.fpas) · [Footprints](../../../../tests/fpas/std/game/tilemap/footprints.fpas) | Revision tracking, conflicting snapshots, 24 unload and 24 restore orders, and the 4096-cell limit |
| [Movement](../../../../tests/fpas/std/game/physics2d/movement.fpas) · [Swept contacts](../../../../tests/fpas/std/game/physics2d/sweep.fpas) · [Numeric limits](../../../../tests/fpas/std/game/physics2d/limits.fpas) · [Collision tiles](../../../../tests/fpas/std/game/physics2d/tiles.fpas) | Gravity, one-way platforms, simultaneous contacts, exact hit order, overflow and region boundaries |
| [Independent samples](../../../../tests/fpas/std/game/physics2d/reference.fpas) · [Jump replay](../../../../tests/fpas/std/game/physics2d/replay.fpas) | Compare contacts and motion in 4459 cases. Check all 60 jump ticks against manual steps. |
| [Navigation fixtures](../../../../tests/fpas/std/game/navigation/fixtures.fpas) · [Paths](../../../../tests/fpas/std/game/navigation/paths.fpas) · [Corner rules](../../../../tests/fpas/std/game/navigation/diagonals.fpas) · [Search limits](../../../../tests/fpas/std/game/navigation/limits.fpas) | Travel costs, ties, one-way edges, four diagonal policies, sparse maps and the read budget |
| [Route dependencies](../../../../tests/fpas/std/game/navigation/regions.fpas) · [Navigation workers](../../../../tests/fpas/std/game/navigation/workers.fpas) · [Reference costs](../../../../tests/fpas/std/game/navigation/reference.fpas) | Reject stale results from two workers. Check A* and range costs for 750 destinations. |
| [UI fixtures](../../../../tests/fpas/std/game/ui/fixtures.fpas) · [Layout](../../../../tests/fpas/std/game/ui/layout.fpas) | Flow, anchors, clipping, deferred resize, invalid trees and control limits |
| [Bitmap text](../../../../tests/fpas/std/game/ui/font.fpas) · [Proportional text](../../../../tests/fpas/std/game/ui/typography.fpas) · [Skin and typeface](../../../../tests/fpas/std/game/ui/skin.fpas) | Font metrics, fallback, clipping and skin geometry. Check sprite budgets from 1 through 16385. |
| [Pointer](../../../../tests/fpas/std/game/ui/pointer.fpas) · [Scroll input](../../../../tests/fpas/std/game/ui/scroll.fpas) · [Control picking](../../../../tests/fpas/std/game/ui/picking.fpas) | Capture, drops, nested scrolling and 38318 picking points at 16 scales |
| [Dialogs](../../../../tests/fpas/std/game/ui/modal.fpas) · [Game commands](../../../../tests/fpas/std/game/ui/dispatch.fpas) | Focus restoration, blocked input, local changes and ordered commands |
| [UI startup](../../../../tests/fpas/std/game/ui/desktop.fpas) · [Window controls](../../../../tests/fpas/std/game/ui/windows.fpas) | Atlas conflicts, modal state, pause restoration and draggable windows |
| [Desktop](../../../../tests/fpas/std/game/desktop.fpas) · [SDK](../../../../tests/native/game/sdk.fpas) | Exit and restart, failed writes, upload lifetime, playback, API visibility and the standalone [replay example](../../../../examples/std/game/replay.fpas) |
| [Portable example](../../../../tests/native/game/courier.fpas) · [Portable maps](../../../../tests/native/game/isles.fpas) · [Portable controls](../../../../tests/native/game/harbor.fpas) · [Portable missions](../../../../tests/native/game/missions.fpas) | Build outside the checkout. Check deliveries, 484 cell centers, 484 movement decisions, controls and saved missions. |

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

For an extended checkpoint comparison, include the initial and final steps.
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
| Full command budget | Repeat one pixel across a 128 by 128 grid. Expect 16384 sprites in one draw and 1310720 geometry bytes. |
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

[Game sessions](../game.md) · [Host](host.md) · [Desktop](desktop.md)
