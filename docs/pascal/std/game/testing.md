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
| [Timing](../../../../tests/fpas/std/game/timing.fpas) | Default 20 Hz, catch-up limit, persistent overload, fractional ticks, irregular intervals and overflow before multiplication |
| [Clock](../../../../tests/fpas/std/game/clock.fpas) | Native and simulated readings, pause, suspension, backward samples, manual steps and retained debt |
| [Queue](../../../../tests/fpas/std/game/queue.fpas) | Full and duplicate rejection, 64-bit ordering, independent copies, slot reuse and effect order across updates |
| [Keys](../../../../tests/fpas/std/game/keys.fpas) | Short taps, repeated presses, ignored keys, ordered focus loss and rejected input |
| [Turns](../../../../tests/fpas/std/game/turns.fpas) | Orders, repeated views, rejection of timed calls and explicit transfer of control |
| [Replay](../../../../tests/fpas/std/game/replay.fpas) | Exact manual steps and comparison at three simulated display rates |
| [Host](../../../../tests/fpas/std/game/host.fpas) | Idle turns, frame requests, pause, suspension, deadlines, tick debt, one-time effects and shutdown |
| [Deferred work](../../../../tests/fpas/std/game/work.fpas) | Reverse completion order, owner wake, replacement, cancellation and closed admission |
| [Capacity](../../../../tests/fpas/std/game/capacity.fpas) | A game job waits while a decoder and simulated output play a WAV file in the same scope |
| [Desktop](../../../../tests/fpas/std/game/desktop.fpas) | Worker limits and invalid options. Optional device checks cover failure, restart, wake and playback. |
| [SDK](../../../../tests/native/game/sdk.fpas) | Private implementation units, private session fields, public reference and a standalone [example](../../../../examples/std/game/replay.fpas) |
| [Portable example](../../../../tests/native/game/courier.fpas) | Copy the four Night Mail sources to an empty directory, build with the installed SDK and compare the entire walk with its replay |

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

## Test a native window

Set `FPAS_TEST_GAME=yes` to run the [desktop tests](../../../../tests/fpas/std/game/desktop.fpas) with the default window backend.
On Linux, set it to `wayland` or `x11` to test that backend explicitly.
These tests open temporary windows and require Vulkan.
Add `FPAS_TEST_AUDIO=yes` to test a real output with a zero-gain clip.

On Windows, run these commands in a new PowerShell session.

```powershell
$env:FPAS_TEST_GAME = 'yes'
$env:FPAS_TEST_AUDIO = 'yes'
bin/fpas.exe test tests/fpas/std/game-tests.fpasproj
bin/fpas.exe test --release tests/fpas/std/game-tests.fpasproj
```

On Linux or WSL, use the Linux SDK in a checkout on the Linux filesystem.

```sh
FPAS_TEST_GAME=wayland FPAS_TEST_AUDIO=yes bin/fpas test tests/fpas/std/game-tests.fpasproj
FPAS_TEST_GAME=x11 FPAS_TEST_AUDIO=yes bin/fpas test tests/fpas/std/game-tests.fpasproj
```

Repeat with `test --release` for the optimized build.

| Case | Expected result |
| --- | --- |
| Invalid camera while a job waits | Report `Graphics(InvalidFrame)`, settle the job and allow another window in the same process. |
| Idle window | Wait without a deadline. Accept a worker wake and commit a historical step followed by a live step. |
| Missing endpoint | Record `NoOutput`, mute the live cue and reach the same model at step 2. |
| Invalid request and missing WAV file | Record both failures. The valid clip starts and ends once. |

Run [Night Mail](courier.md#choose-a-run) with `--once` to check the selected output and sample rate.
Use `--turns --mute` for an input check. Press Enter eight times, resize the window, press R twice and close with Esc.
Expect position 176 and two muted contacts. The number of frames can vary.

[Game sessions](../game.md) · [Host](host.md) · [Desktop](desktop.md) · [Verification results](../../../future/game/engine.md#host-verification)
