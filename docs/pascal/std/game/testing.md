# Verify game sessions

Run these commands from the repository root with the [published SDK](../../program-structure/bootstrap.md).
Use `bin/fpas.exe` on Windows. The tests need no window, graphics driver or sound device.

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
| [SDK](../../../../tests/native/game/sdk.fpas) | Private implementation units, private session fields, public reference and a standalone [example](../../../../examples/std/game/replay.fpas) |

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

The simulated display rates test the scheduling policy. The [host plan](../../../future/game/engine.md#42-host-and-effects) covers device integration.

[Game sessions](../game.md) · [2D engine plan](../../../future/game/engine.md#41-tick-and-input)
