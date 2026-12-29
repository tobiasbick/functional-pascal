# FPas Game (fpas-endless-game)

A cozy endless sandbox game built with native FPAS and `Std.Game`.
The game includes an animated title screen, a radius-5 grass hex island with three-state fog of war, and GPU wind sway on visible grass tufts.
It also includes a wood and cream interface with green selection highlights (`Lager`, `Bauen`, `Inspektor`, speed controls, and pause menu).
[Momo the rabbit](#momo-the-builder) collects logs and builds the houses you plan.
Fips the red panda plants trees and looks after the grove.
[Bruno the beaver](#bruno-and-the-log-stores) cuts mature trees and carries the logs to storage.

## Run

Run these commands from `apps/fpas-endless-game` with the installed FPAS SDK on `PATH`.

```sh
fpas build --release fpas-endless-game.fpasproj
./fpas-endless-game
```

On Windows PowerShell, run `fpas.exe build --release fpas-endless-game.fpasproj`, then `.\fpas-endless-game.exe`.

Keep the working directory at `apps/fpas-endless-game` so the application loads its `assets/*.png` files.
Pass `--once` to render one frame and exit with a status report.
Add `--play` to start on a generated island.

Use `--reference` to open the same village for each visual comparison.
The game starts paused with Fips selected and Bruno on the way to the store.
Select `1×` or `2×` to resume work. The village uses the normal simulation and camera controls.

## Menu text

The game tries local fonts once at startup and draws text from a signed distance field.
On Windows it tries Arial Rounded MT Bold, Segoe UI Semibold, Trebuchet MS, Segoe UI, Arial and Tahoma.
On Linux it tries Nunito, DejaVu Sans, Liberation Sans and Noto Sans.
If no suitable face is available, the built-in bitmap displays ASCII text. For example, `Menü` becomes `Menue` and `–10` becomes `-10`.
The illustrated skin stays active in both cases. The game includes no font file.

## Controls

- In `Einstellungen`, click `Nächste Insel` to cycle through 15%, 25% and 35% water. The default is 25%.
- Click `Neues Spiel` to generate a new island. The game rounds each share to whole hexes.
- Hills cover 30% of the 91 tiles. Meadows cover the remaining land. The seven central tiles stay flat and dry. Woodland surrounds the clearing. A small pond counts toward the water share.
- Left-click a hex tile to select it in `Inspektor`; click it again or short right-click to reveal fog of war around it (hills grant +1 sight, mountains grant +2).
- Right-click and drag, or use `WASD` / arrow keys, to pan the camera; scroll the mouse wheel to zoom; press `Space` to pause or resume.
- Drag floating windows (`Lager`, `Inspektor`) and dialogs by their title bars.
- Click `×` to close a window. Use the magnifier for the inspector and the gear for the pause menu.
- The counter shows stored wood and total space. Click it to open the stock window.
- The bottom dock moves to the left when you open construction or terrain tools.
- Press `Escape` to close an open dialog or open the pause menu in game.

## Momo the builder

Open `Bauen` and choose a building card. A translucent building marks a valid site. A red outline marks a blocked site. Click an empty, explored land tile with a walking route to the other sites.
You can place sites in any order, even while the game is paused or the stores are empty.

1. Place `Bauhütte`. Momo arrives with a kit and builds his workshop first.
2. Place `Holzlager`. Momo uses a second kit for the first store. It starts with eight logs.
3. Choose sites for the [forester](#fips-the-forester) and the [woodcutter](#bruno-and-the-log-stores). Each home takes four logs.
4. Place additional stores as needed. Momo builds them after both residents move in. Each store takes four logs.

Momo takes one log at a time from a reachable store and carries it to the site.
The bar above the scaffolding shows deliveries and construction progress.
Momo waits for Bruno to deliver more wood if supplies run out.
Click Momo, his workshop or a site to check his current job and the number of sites left.

## Fips the forester

1. Open `Bauen` and select `Forsthaus`, or press `F` outside God Mode.
2. Select an explored, empty land tile with a walkable neighbor. Momo builds the cottage and Fips moves in.
3. Click Fips or his cottage to give him an order. Press `F` again to center the view on Fips.

| Command | Result |
| --- | --- |
| `Revier festlegen` | [Choose which tiles Fips tends.](#forest-district) |
| `Baum pflanzen` | Select a clearing. Fips walks there, plants one tree and resumes his routine. |
| `Gehe zu ...` | Select a destination, even in fog. Fips walks toward it and resumes work after the trip. |
| `Nach Hause` | Fips returns to his cottage to rest and refill his bag. |
| `Hier warten` | Fips finishes his current step and waits for another order. |
| `Wald pflegen` | Fips resumes automatic care of the grove. |

Fips can carry three seedlings. He gets more at home without using your supplies.
He reveals terrain as he walks. The player and Fips each have their own field of view.
He can cross explored land with a height difference of one level per step.
He checks the trees and naps when there is no planting to do.
Saplings grow for 18 simulation seconds. The game supports one cottage per island.

## Forest district

By default, Fips tends the two rings around his cottage. He plants on each reachable clearing and replaces lost trees.

1. Click Fips or his cottage.
2. Select `Revier festlegen`. Fips waits while you edit the turquoise marks.
3. Click a tile to add or remove it. Select `Auswahl leeren` to start over or `Ganze Insel` to select the whole island.
4. Select `Übernehmen` to start work or `Abbrechen` to keep the previous district.

You can mark tiles in fog. Fips explores on foot and skips water.
The panel shows the number of wooded tiles and the district size. The count excludes known water and building sites.
Fips can cross other land to reach his district. Only a direct planting order lets him plant outside it.
Removing a mark leaves the tree in place. Apply an empty district to stop automatic planting.

## Bruno and the log stores

1. Plan the `Brunos Hütte` in [the build menu](#momo-the-builder). Bruno moves in when Momo finishes the cabin.
2. Click Bruno, his cabin or a store to check his work. Select `Pause machen` to stop him or `Weiterarbeiten` to resume.

Bruno cuts mature trees in [Fips's district](#forest-district). Each swing sequence removes one tree, including in groups of three.
He carries one log to a reachable store with space. The stock increases when he unloads it.
Fips replants clearings. All three residents reveal land as they walk.

Each store holds 24 logs. Open `Lager` for the total stock and capacity.
If all stores are full, Bruno rests at home. Each additional store costs four delivered logs.
Construction uses the logs when you select a valid site. The new capacity becomes available when construction ends.

## Footpaths

When Momo finishes a building, she connects its entrance to a reachable finished building if one exists.
She prefers existing paths. Residents follow the curves of the sand paths in both directions.

Each road section counts completed crossings in both directions. Select a tile and open the inspector to read the counts.
Residents prefer connected roads. A road becomes wider and firmer through its first 32 crossings. The counter keeps increasing.
Trips to trees and unfinished sites leave the grass intact. Water and steep slopes block routes.
When the route changes, surviving sections retain their traffic counts.

## God Mode

Press `G` or select `Gelände` while playing. The editor shows the whole island.
Terrain tools skip buildings. If water or cliffs cut off a resident's route home, the resident returns home with any load.
Press `G` again to restore the previous fog of war. Your edits stay on the island until you start a new game or quit.

1. Choose `1 Feld` for one tile or `7 Felder` for a tile and its six neighbors.
2. Select a tool. Green outlines show which tiles will change. Red outlines show unchanged tiles. Left-click to apply. A short right-click selects a tile without editing it.
3. To repeat an operation on the selected tile, use `Hier anwenden` in the inspector.
4. Press `U` or select `Zurück` to undo a click. The editor keeps the last 32 changes.

| Tool | Effect |
| --- | --- |
| `Heben` / `Senken` | Raise or lower each tile by one level within −3 to +3. Below zero, water covers the tile and removes its trees. At zero, the tile becomes dry land. |
| `Baum` | Set each land tile to one tree. |
| `Wald` | Plant three trees per land tile. |
| `Roden` | Remove the trees. |

## Check and test

```sh
fpas check fpas-endless-game.workspace
fpas test tests/tests.fpasproj
```

The tests run without a display. They check German and English controls at 1280 × 720 and 1920 × 1080.
The local-font test uses an installed face when one is available. The bitmap test always runs.

### Visual regression tests

Run the [visual checks](visual/main.fpas) from the game directory on a machine with Vulkan.

```sh
fpas build --release visual/visual.fpasproj .build/visual-check
./.build/visual-check
```

The test renders the island, a village built by Momo, the reference scene, a building preview and the forest brush.
It uses the built-in bitmap font for repeatable results across machines. It compares 4 × 4 pixel averages with five PPM files.
A frame fails if more than 48 channel samples differ by over 14 levels or the mean absolute difference exceeds 0.5.
Use `--record` only to replace the comparison images after visual review.

## Files and documentation

- [Architecture and implementation](docs/README.md)
- [Game concept](docs/concept.md)
- [Workspace](fpas-endless-game.workspace)
- [Program manifest](fpas-endless-game.fpasproj)
- [Library manifest](endless.fpasproj)
- [Test manifest](tests/tests.fpasproj)
- [Entry point](src/main.fpas)
