# Travel across Lantern Isles

Use `--travel` to move a lantern bearer across a square or hexagonal island.
The example uses [navigation](navigation.md) for movement and the [tile board](regions.md) for terrain, buildings and fences.

## Run the example

Copy the [Lantern Isles directory](../../../../examples/std/game/isles) with all its subdirectories.
From the directory that contains `main.fpas`, run one of these commands with an [installed SDK](../../program-structure/build/bootstrap.md).

```sh
fpas run main.fpas -- --travel
fpas run main.fpas -- --travel --pointy
fpas run main.fpas -- --travel --flat --zoom --once
fpas run main.fpas -- --travel --headless
```

The interactive example needs a [Vulkan desktop](desktop.md). On Linux, add `--wayland` or `--x11` to select a backend.
The example generates the pixel art at startup and uses one atlas. It needs no sound device.

## Make a move

1. Start with `--travel`. Keep the pointer outside the island to see the initial route.
2. Follow the gold markers from (−2, −2) to the flag at (2, 1).
   The seven steps cost nine of the twelve available points.
3. Pan with the arrow keys. Press Z to change the zoom. Press Space to change the projection of this island.
   The route and prices stay the same.
4. Press Enter to follow the selected route. Three points remain.
5. Press R to restore the twelve points. The traveler stays at the destination.

| Control | Result |
| --- | --- |
| Move the pointer to a cell | Select the destination and show the cheapest route if it fits the budget. |
| Left-click | Move to that cell if the traveler can reach it this turn. |
| Enter | Move to the selected destination. |
| Right-click | Put a fence on a free land cell or remove that fence. The traveler cannot stand on a fence. |
| 1 or 2 | Show the square island as a grid or as diamonds. |
| 3 or 4 | Show the axial island with pointy or flat hexagons. |
| Escape | Close the window and print the final position, total cost and remaining points. |

Each island keeps its own traveler, budget and fences.
Use `--built` to start with a workshop on the selected island. Omit `--travel` to [build and remove workshops](isles.md#build-a-workshop).

## Read the prices

Roads cost one point per step. Grass costs two. Sand costs three.
The traveler cannot enter water, a tree, a building or a fence.
The starting cell costs zero. Each number shows the minimum total price from that start.
Blue markers show other destinations in range. Gold markers show the selected route.

The panel shows the unspent points and the cost of the selected move.
`TOO FAR` means a legal route costs more than the remaining points.
`BLOCKED` means the goal is blocked or disconnected. Neither selection spends points.

Place a fence on a road. Point to the original destination again.
The example checks the region revisions before using either the range or the route.
It recomputes each stale result and checks the cost of each edge before it commits the move.

## Check the result

Run `fpas run main.fpas -- --travel --headless`. Expect these lines.

```text
Views 4 destinations 484 reachable 158
Steps 7 paid 9 remaining 3
Pan zoom projection fences and stale plans checked
```

The check reads the number of each marker from the atlas coordinates and attempts all 121 destinations in each view.
The count of 158 includes the four starting positions. Each move starts from the original board.
The check also queues a map change and a click before the same turn.
The click must apply to the island in the last displayed frame.

With `--once`, the program checks the displayed projection, the camera target, one texture upload and one draw call.
Use the [native game tests](testing.md#test-a-native-window) to check both travel and workshop mode with the published SDK.

## Sources

| File | Purpose |
| --- | --- |
| [Travel rules](../../../../examples/std/game/isles/isles/travel.fpas) | Plan a journey, check its revisions and charge the traveler. |
| [Markers](../../../../examples/std/game/isles/isles/travel/markers.fpas) | Project the path, cost markers, flag and traveler into the selected view. |
| [Artwork](../../../../examples/std/game/isles/isles/art/signs.fpas) | Draw the traveler, fences, digits and control panels in the atlas. |
| [Travel checks](../../../../examples/std/game/isles/isles/travel/checks.fpas) | Compare movement costs with the markers. Test input, edits and stale results. |

See [Lantern Isles](isles.md#run-the-example) for the shared program, island model, controls and drawing code.
