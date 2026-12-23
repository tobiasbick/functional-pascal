# Save and resume an island mission

[Beacon Watch and Lamp Relay](missions.md) store a [game checkpoint](../game.md#save-a-step) with their own version number.
Each game saves the last committed step and the input that still awaits a step.
The [desktop loop](desktop.md#save-on-exit) creates a new window, textures, controls and sound resources for each run.

## Save a live game

Run the commands beside [the mission programs](missions.md#start-a-mission).
Use a writable directory. An existing file at the save path is replaced after a successful write.

```sh
fpas run relay.fpas -- --save trip.json
fpas run relay.fpas -- --load trip.json --save trip.json
```

1. Build the marked workshop and send the carrier.
2. Press P during the trip. Close the window while the pause dialog is open.
3. Run the second command. The dialog opens over the saved view.
4. Choose **Resume**. The carrier continues from its saved position.
5. Check the stock in the panel. Each lamp moves from workshop to carrier to depot once.

Use the same options with `watch.fpas` to store a patrol.
The saved projection takes priority over `--flat` or `--grid`.
Use a separate file for each mission. A load without `--save` leaves the file unchanged.

## Compare a resumed run

Create a checkpoint during each recorded mission. Then finish each file without devices.

```sh
fpas run watch.fpas -- --headless --save watch.json
fpas run watch.fpas -- --headless --load watch.json
fpas run relay.fpas -- --headless --save relay.json
fpas run relay.fpas -- --headless --load relay.json
```

The save commands run the [complete checks](missions.md#replay-the-orders) and store an intermediate state.
The load commands resume the simulation and consume the remaining input. They also finish any active delivery.
Expect these reports from the two load commands.

```text
Beacon Watch step 6 turn 3 visits 2 cost 17 points 12
Resumed at 4 new effects 3 playback 0
Lamp Relay step 43 stock 2 cargo 0 depot 4
Resumed at 8 new effects 5 playback 0
```

| Checkpoint | Committed state | Input still in the queue |
| --- | --- | --- |
| Patrol, step 4 | Scout selected at Eastgate on turn two. The first trip cost nine points. | Clear held keys and move west on step 5. End the turn on step 6. |
| Delivery, tick 8 | Four lamps at the workshop and two on the road. Seven travel ticks have elapsed. | Clear held keys and attempt another dispatch on tick 10. Dispatch again on tick 24. |

Each replay compares the model, random state, step, held keys, pause flag, pending input and ordered effects after each subsequent step.
The second dispatch on tick 10 must leave the cargo and random state unchanged.
A load of a completed mission produces no further effects.

To hear only the new bells, run the two automatic games with the same files.

```sh
fpas run watch.fpas -- --once --load watch.json
fpas run relay.fpas -- --once --load relay.json
```

Expect three live bells for the patrol and five for the delivery.
The automatic relay also shows the idle ticks through tick 50.
With `--mute`, the same effects count as muted. Historical effects never enter the audio queue.

## Read the file

The application writes one UTF-8 JSON object with `lantern` set to 1.
The reader checks the version, field order, field types and mission before starting the desktop.
It rejects extra fields, invalid positions, impossible inventories and files larger than 64 KiB.

| Field | Stored value |
| --- | --- |
| `step`, `paused` | Committed step and application pause. Hiding a window does not set the stored pause. |
| `model.view`, `model.random` | Projection and the unsigned 64-bit counter of the [random generator](../math/random.md). |
| Patrol model | Axial unit coordinates, selection, points, total cost, turn and visits. |
| Delivery model | Workshop coordinates or `null`, stock, cargo, delivered quantity and travel ticks. The loader derives the route from the island. |
| `held` | Up to 128 distinct physical key codes in increasing order. |
| `pending` | Up to 128 orders for the next 128 steps. Each entry contains the target step, sequence, order and key change. A pick adds cell coordinates. |

The initial seed is 48. A turn change draws a new movement allowance. Each accepted dispatch draws the load size.
The loader restores the generator counter before the next draw.
The file excludes elapsed wall time, past sounds, textures, worker tasks and UI focus.

## Source files

The [mission programs](missions.md#source-files) share these units in `isles/missions`.

| Unit | Responsibility |
| --- | --- |
| [storage.fpas](../../../../examples/std/game/isles/isles/missions/storage.fpas) | Encode the checkpoint, bound reads and publish the file through the durable file operations. |
| [storage/values.fpas](../../../../examples/std/game/isles/isles/missions/storage/values.fpas) | Read and write scalar fields and grid coordinates. |
| [storage/model.fpas](../../../../examples/std/game/isles/isles/missions/storage/model.fpas) | Validate the mission and reconstruct its random state and route. |
| [storage/input.fpas](../../../../examples/std/game/isles/isles/missions/storage/input.fpas) | Preserve the target, sequence, key edge and order of each action. |
| [checks/resume.fpas](../../../../examples/std/game/isles/isles/missions/checks/resume.fpas) | Compare uninterrupted and resumed steps. Reject invalid files and repeated sounds. |

[Game host](host.md) · [Test the reference scenarios](testing.md#check-the-reference-scenarios)
