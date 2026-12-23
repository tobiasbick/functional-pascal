# Lantern Isles

Build a workshop on a small island. Switch between orthogonal and isometric tiles on the square map.
Use a second island to try pointy and flat hexagons. Each island keeps its own buildings when you change the view.
Use [travel mode](travel.md) to plan a route on either island and spend movement points.
Use the same islands to [patrol two cities or deliver lamps](missions.md). These missions have separate programs and [save files](missions-save.md).

## Run the example

Copy [main.fpas](../../../../examples/std/game/isles/main.fpas) into an empty directory.
Copy the entire [isles subdirectory](../../../../examples/std/game/isles/isles), including the [travel files](travel.md#sources).
Both modes use the same executable.

| File | Purpose |
| --- | --- |
| [isles/world.fpas](../../../../examples/std/game/isles/isles/world.fpas) | Create two boards. Check land and occupancy before placing a workshop. |
| [isles/controls.fpas](../../../../examples/std/game/isles/isles/controls.fpas) | Route input to the top panel or the displayed island. |
| [isles/view.fpas](../../../../examples/std/game/isles/isles/view.fpas) | Draw terrain for all island programs. Add the preview and controls for the editor. |
| [isles/checks.fpas](../../../../examples/std/game/isles/isles/checks.fpas) | Check cell selection and workshop edits with or without a window. |
| [isles/probe.fpas](../../../../examples/std/game/isles/isles/probe.fpas) | Prepare the displayed frame and send test clicks and keys to the game. |
| [isles/art/ink.fpas](../../../../examples/std/game/isles/isles/art/ink.fpas) | Set pixels and draw shapes in the atlas. |
| [isles/art/ground.fpas](../../../../examples/std/game/isles/isles/art/ground.fpas) | Draw terrain and outlines for each tile shape. |
| [isles/art/objects.fpas](../../../../examples/std/game/isles/isles/art/objects.fpas) | Draw the trees, cottages, beacons and workshop. |
| [isles/art/captions.fpas](../../../../examples/std/game/isles/isles/art/captions.fpas) | Draw labels for the controls. |

Run these commands with an [installed SDK](../../program-structure/bootstrap.md) in the directory that contains `main.fpas`.

```sh
fpas run main.fpas
fpas run main.fpas -- --flat --zoom --built
fpas run main.fpas -- --travel --pointy
fpas run main.fpas -- --headless
```

The interactive example needs a [Vulkan desktop](desktop.md). It uses no sound device or external art files.
On Linux, add `--wayland` or `--x11` to select the window backend.

## Build a workshop

1. Start in the isometric view. Move the pointer to a patch of open land.
   The preview starts at the selected cell and covers a 2 × 2 block of logical coordinates.
2. Left-click to place the workshop. Each of the four cells must be on the map, dry and free.
   A path marker can share a cell with a workshop.
3. Press Space to switch to the orthogonal view. Find the same workshop.
4. Right-click any of its four cells to remove it. The ground and path markers stay in place.
   The trees, cottages and beacons are permanent.
5. Press 3 to switch to the hexagonal island. Repeat the placement and switch to flat hexagons with Space.

| Key or control | Action | Startup option |
| --- | --- | --- |
| 1 or GRID | Square map with orthogonal tiles | `--grid` |
| 2 or ISO | Square map with diamonds | Default |
| 3 or POINTY | Axial map with pointy hexagons | `--pointy` |
| 4 or FLAT | Axial map with flat hexagons | `--flat` |
| Space | Change the view of the current island | |
| Arrow keys | Move the camera by one logical cell | |
| Z | Switch between zoom one and two | `--zoom` starts at two |
| Esc | Close the window and print the counters | |

## Check the result

Each island has 121 cells with both coordinates from −5 through 5.
Four [regions](regions.md) with eight cells per side meet at cell (0, 0).
Use `--built` to place a workshop at (−1, −1). It occupies one cell in each region.

Use `--once` to close after the first displayed frame. The example checks the [displayed projection](projection.md#select-a-displayed-cell),
the cell at the camera target, one atlas upload and one draw call. It sets a 15-second deadline.

Use `--headless` to check all 121 centers in each of the four views without opening a window.
The check also places a workshop across the region boundaries and removes it from another cell after a view change.

```text
Views 4 centers 484 regions 4
Workshops built 1 removed 1
```

[Tile maps](tilemap.md) · [Test commands](testing.md#test-a-native-window) · [Results](../../../future/game/engine.md#tile-map-verification)
