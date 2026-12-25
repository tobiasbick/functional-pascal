# Beacon Watch and Lamp Relay

Play two missions on [Lantern Isles](isles.md).
In Beacon Watch you patrol two cities on a hexagonal island.
In Lamp Relay you build a workshop and deliver six lamps across a region boundary.
Both games use the [desktop loop](desktop.md) and can [save a mission](missions-save.md).

## Start a mission

Copy [watch.fpas](../../../../examples/std/game/isles/watch.fpas), [relay.fpas](../../../../examples/std/game/isles/relay.fpas)
and the [isles subdirectory](../../../../examples/std/game/isles/isles) into one directory.
Run the commands beside the two programs with the [installed SDK](../../program-structure/build/distribution.md).

```sh
fpas run watch.fpas
fpas run relay.fpas
```

The window needs [Vulkan](../graphics/vulkan.md). The games draw their own images and generate three bell sounds.
Use `--mute` to leave the audio device closed. On Linux, select `--wayland` or `--x11` to test one window backend.

| Input | Result |
| --- | --- |
| Primary mouse button | Pick a cell or use a command on the right panel. |
| Enter | Use the main command. If a button has focus, activate that button. |
| Space or **Switch view** | Change the projection. Space activates the focused button when one has focus. |
| Tab or Shift+Tab | Move focus between available buttons. |
| P | Pause the mission and open a dialog. Use **Resume** or Escape to continue. |
| R or **Restart** | Start the mission again in the current view with the original random seed. |
| Escape or **Quit** | Close the active mission. A dialog receives Escape first. |

## Patrol the cities

1. Select the red scout at Westgate. You can also use **Select scout**.
2. Read the numbers on the hexagons. Each number gives the lowest cost to reach that cell.
3. Use **Switch view** to change from pointy to flat hexagons. The range and route stay the same.
4. Select Eastgate at (2, 1) or use **Move to Eastgate**. The first trip costs nine of the twelve points.
5. Use **End turn** or press E. The next watch starts with ten to twelve points.
6. Select the scout and return to Westgate at (−2, −2). The return trip costs eight points.

The gold route shows the next city. You can move to any numbered cell.
A road costs one point to enter, sand costs three and other open land costs two.
An unreachable destination leaves the scout and the movement points unchanged.
Only **End turn** changes the turn number. Waiting for input consumes no steps.

## Deliver the lamps

1. Select the northwest corner of a clear two-by-two site in the west.
   Use **Build workshop** for the marked site at (−3, −1).
2. Keep the exit below the southeast cell free. A blocked exit or a missing route prevents construction.
3. Use **Send carrier**. The workshop transfers one or two lamps to the carrier.
4. Watch the region change from west to east on the panel. Switch views during the trip.
5. Check the depot when the carrier arrives. Send another load until all six lamps reach the depot.

The carrier travels one edge every five ticks at ten ticks per second.
The workshop, carrier and depot always hold six lamps in total.
The depot lights show the delivered quantity. The game ignores a second dispatch during a trip.

## Replay the orders

```sh
fpas run watch.fpas -- --flat --once
fpas run relay.fpas -- --grid --once
fpas run watch.fpas -- --headless
fpas run relay.fpas -- --headless
```

The first two commands use the other starting view and close after the last automatic step.
The [counters](desktop.md#inspect-the-result) include the simulation, drawing and sound measurements.
The last two commands check both views without opening a window, renderer or sound device.
Expect these two reports.

```text
Beacon Watch | views 2 steps 6 turns 3 prices 9 8 arrivals 2 bells 6
Resume 4 pending 3 live 3 history 0
Frames 30 60 144 manual | pause focus delay | worker orders 2
```

```text
Lamp Relay | views 2 steps 50 crossings 11 33 deliveries 21 43 stock 2 cargo 0 depot 4 bells 7
Resume 8 pending 3 live 5 history 0
Frames 30 60 144 manual | pause focus delay | worker orders 2
```

The patrol ends each watch after one visit. The third watch starts at Westgate.
The automatic relay sends two loads. They cross into the eastern region on ticks 11 and 33.
They arrive on ticks 21 and 43. The replay continues to tick 50 to check for duplicate transfers.

## Source files

The two programs share the [island and terrain](isles.md#run-the-example), [route rules](travel.md#sources) and [save format](missions-save.md#source-files).
Keep the following units in `isles/missions`.

| Unit | Responsibility |
| --- | --- |
| [launch.fpas](../../../../examples/std/game/isles/isles/missions/launch.fpas) | Parse the command line and select a live game, automatic run or replay. |
| [orders.fpas](../../../../examples/std/game/isles/isles/missions/orders.fpas) | Define actions, effects, the depot and the suggested building site. |
| [rules.fpas](../../../../examples/std/game/isles/isles/missions/rules.fpas) | Apply each ordered batch to the model and advance a shipment. |
| [watch.fpas](../../../../examples/std/game/isles/isles/missions/watch.fpas) | Select the scout, check a route and spend movement points. |
| [relay.fpas](../../../../examples/std/game/isles/isles/missions/relay.fpas) | Place a workshop, find the exit route and transfer stock. |
| [play.fpas](../../../../examples/std/game/isles/isles/missions/play.fpas) | Open the desktop, schedule pending turns and print measurements. |
| [presentation/art.fpas](../../../../examples/std/game/isles/isles/missions/presentation/art.fpas) | Add gates, lights and route marks to the island atlas. |
| [presentation/chart.fpas](../../../../examples/std/game/isles/isles/missions/presentation/chart.fpas) | Draw the scout, movement range, workshop and moving carrier. |
| [presentation/panel.fpas](../../../../examples/std/game/isles/isles/missions/presentation/panel.fpas) | Show orders, quantities and the pause dialog. |
| [presentation/controls.fpas](../../../../examples/std/game/isles/isles/missions/presentation/controls.fpas) | Interpret keys and select cells on the displayed map. |
| [presentation/bells.fpas](../../../../examples/std/game/isles/isles/missions/presentation/bells.fpas) | Map committed effects to short, synthesized clips. |
| [recording.fpas](../../../../examples/std/game/isles/isles/missions/recording.fpas) | Queue both traces with their original step and sequence numbers. |
| [checks.fpas](../../../../examples/std/game/isles/isles/missions/checks.fpas) | Compare the two projections and check each expected bell. |
| [checks/limits.fpas](../../../../examples/std/game/isles/isles/missions/checks/limits.fpas) | Try every destination and site. Deliver the entire stock. |
| [checks/views.fpas](../../../../examples/std/game/isles/isles/missions/checks/views.fpas) | Pick 121 displayed cell centers and use the panel across a view change. |
| [checks/timing.fpas](../../../../examples/std/game/isles/isles/missions/checks/timing.fpas) | Compare manual steps with three display rates, a pause and a delayed pass. |
| [checks/workers.fpas](../../../../examples/std/game/isles/isles/missions/checks/workers.fpas) | Delay each of two route jobs in turn and check the same commit. |

[Save and resume](missions-save.md) · [Game tests](testing.md) · [Night Mail delivery](jump.md)
