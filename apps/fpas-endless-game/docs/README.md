# Architecture

`fpas-endless-game` uses `Std.Game.Desktop`, `Std.Game.Scene2D`, `Std.Game.Tilemap`, `Std.Game.Ui`, `Std.Graphics.Png` and `Std.Graphics.TrueType`.
The game simulation runs at a fixed 20 Hz tick rate to drive title-screen animations and GPU wind sway on grass hex tiles.
The same clock drives [construction](../README.md#momo-the-builder), [Fips and his cottage](../README.md#fips-the-forester), sapling growth and wind in the trees.

## Modules

| File | Responsibility |
| --- | --- |
| [main.fpas](../src/main.fpas) | Parse CLI flags, load assets, route mouse hex picks and WASD/arrow panning, and launch the window. |
| [assets.fpas](../src/endless/assets.fpas) | Decode painted PNGs, build procedural sprites and include the selected font image. |
| [editor.fpas](../src/endless/editor.fpas) | Apply terrain and tree brushes and restore the tiles from one stroke. |
| [forest.fpas](../src/endless/forest.fpas) | Draw each tree after its terrain surface and before the next row of tiles. |
| [forester.fpas](../src/endless/forester.fpas) | Handle player orders, planting, supply trips and patrols. |
| [forester/district.fpas](../src/endless/forester/district.fpas) | Select district cells and find the next clearing or scouting destination. |
| [paths.fpas](../src/endless/paths.fpas) | Track foot traffic and find the lowest-cost routes across known land with Dijkstra's algorithm. |
| [trails.fpas](../src/endless/trails.fpas) | Draw each worn path once at the height of its endpoints. |
| [builder.fpas](../src/endless/builder.fpas) | Reserve sites, assign jobs, collect logs and open completed buildings. |
| [builder/view.fpas](../src/endless/builder/view.fpas) | Draw Momo, his workshop, scaffolding and progress bars. |
| [menu/builder.fpas](../src/endless/menu/builder.fpas) | Show placement instructions, material costs, current work and waiting sites. |
| [tests/builder.fpas](../tests/builder.fpas) | Check starter supplies, site order, transport, flooding, construction and controls. |
| [residents.fpas](../src/endless/residents.fpas) | Share walking positions, sprite geometry, shadows and hit regions. |
| [lumber.fpas](../src/endless/lumber.fpas) | Handle tree maturity, cutting, delivery and storage capacity. |
| [lumber/view.fpas](../src/endless/lumber/view.fpas) | Draw Bruno, the cabin and the log stores. |
| [menu/lumber.fpas](../src/endless/menu/lumber.fpas) | Show job status and stock. |
| [tests/lumber.fpas](../tests/lumber.fpas) | Check harvesting, deliveries, capacity, construction costs, footpaths and worker controls. |
| [forester/view.fpas](../src/endless/forester/view.fpas) | Draw the cottage and resident and expose their screen rectangles for clicks. |
| [menu/forester.fpas](../src/endless/menu/forester.fpas) | Show activity, seedling count and commands. |
| [tests/forester.fpas](../tests/forester.fpas) | Check construction, supply limits, regrowth, orders, route changes, wind and sprite selection. |
| [menu/editor.fpas](../src/endless/menu/editor.fpas) | Build the God Mode palette and map buttons to actions. |
| [tests/editor.fpas](../tests/editor.fpas) | Test brush limits, flooding, undo, tree rendering, fog, picking and the German and English controls. |
| [font.fpas](../src/endless/font.fpas) | Select a local regular face, bake the menu characters and check their coverage. |
| [model.fpas](../src/endless/model.fpas) | Define `ScreenMode`, `Model`, `Settings`, `Action`, save-slot metadata, and deterministic tick updates. |
| [terrain.fpas](../src/endless/terrain.fpas) | Generate connected land, water and walkable hills from a seed and water percentage. |
| [tests/terrain.fpas](../tests/terrain.fpas) | Check elevation shares, seed replay, settings and paths across generated land. |
| [world.fpas](../src/endless/world.fpas) | Define the radius-5 `Shape.Flat` grass hex island (91 tiles), joint player and resident sight, and camera clamping. |
| [theme.fpas](../src/endless/theme.fpas) | Combine the nine-slice parchment skin, colors and selected typeface in `Std.Game.Ui.Theme`. |
| [scene.fpas](../src/endless/scene.fpas) | Build the title scene or the playing hex-island scene with fog of war and wind-swaying grass tufts. |
| [hud.fpas](../src/endless/hud.fpas) | Build the floating in-game `Lager`, `Bauen`, and `Inspektor` windows, top-right speed bar, and modal pause dialog. |
| [menu/state.fpas](../src/endless/menu/state.fpas) | Keep the startup theme in the view callback and handle menu, HUD and dialog signals. |
| [menu/view.fpas](../src/endless/menu/view.fpas) | Switch between the start screen and in-game HUD pages and attach shared modal dialogs. |
| [menu/bitmap.fpas](../src/endless/menu/bitmap.fpas) | Convert labels, tips and list rows to printable ASCII for bitmap display. |
| [tests/menu.fpas](../tests/menu.fpas) | Verify simulation ticks, settings limits, title dialogs, asset loading, and title animations headlessly. |
| [tests/typography.fpas](../tests/typography.fpas) | Check coverage, text bounds, centered buttons, tips, title bars, list rows and sprite counts in both languages and sizes. |
| [tests/world.fpas](../tests/world.fpas) | Verify the 91-hex island, fog-of-war transitions, camera clamping, wind sway, map picking, and HUD layout. |

## Font selection

`Font.Load` tries the [local families](../README.md#menu-text) in order.
For each available face it requests printable ASCII, U+00A0 through U+00FF and U+2013.
It uses the largest whole size from 16 through 18 pixels per em that keeps each line at most 23 pixels high.
Two lines then fit the 46-pixel construction hint. The font must have space advance and visible menu characters.

`Ui.FromAtlas` returns the `ui-font` asset and matching metrics.
Only `ui-font` uses linear sampling. The skin, world sprites and built-in bitmap keep nearest sampling.
`Assets.LoadAll` and `Theme.Cozy` use the same selection. The simulation owns no font data.
If loading fails, the game omits the texture and uses a bitmap scale of two. Display substitutions leave saved names unchanged.
The desktop uploads its bitmap for text and solid fills in either case.
With `--once`, expect 19 uploads with a local font or 18 with the bitmap alone.

## Assets

All PNG assets load relative to the application directory using sRGB straight-alpha RGBA8 pixels.
Missing files fall back cleanly so startup stays reliable.

- `assets/hex-grass.png` holds four seamless hand-painted `128x88` `Shape.Flat` meadow variants.
- `assets/hex-fog.png` holds four `128x88` painted cloud variants (`Hidden`) and one soft mist veil (`Explored`).
- `assets/hex-select.png` holds a `128x88` anti-aliased golden hex border highlight.
- `assets/meadow-terrain.png` covers the land with a continuous yellow-green meadow. The hex grid is a separate overlay.
- `assets/cliff-wall.png` supplies the grass fringe and soil layers on exposed front edges. The visible depth depends on the height difference between tiles.
- `assets/water-terrain.png` supplies the turquoise pond surface. Short reflections drift across tile boundaries.
- `assets/water-props.png` contains four `48x48` sprites. Lily pads and reeds occupy shallow water. Fish swim at different depths.
- `assets/cloud-terrain.png` holds a seamless `512x512` hand-painted cloud-sea texture mapped across unexplored (`Hidden`) fog-of-war hex triangles.
- `assets/momo.png` contains eight poses for the builder in two rows of four `128x128` cells.
- `assets/builder.png` contains the workshop and scaffolding in two `256x256` cells.
- `assets/bruno.png` contains eight poses for the woodcutter. Each cell measures `128x128` pixels.
- `assets/timber.png` contains the cabin and storehouse in two `256x256` cells.
- `assets/forester-home.png` contains the cottage. Smoke rises from the chimney after construction.
- `assets/forester.png` contains eight poses in two rows of four `128x128` cells. The top row includes eye contact, a wave and two strides.
- `assets/trees.png` contains four `128x128` broadleaf and conifer sprites. Tile coordinates determine their species and placement. Wind displaces the upper vertices while the roots stay fixed.
- `assets/grass-tuft.png` contains four `48x40` grass and flower sprites. Tile coordinates determine their placement. The vertex shader animates the wind.

## Controls

- On the start screen, `Neues Spiel` enters the live grass hex island.
- Press `G` to toggle [God Mode](../README.md#god-mode). The editor uses the actual terrain height for picking, including previously hidden tiles.
- Choose sites for [Momo to build](../README.md#momo-the-builder) from the `Bauen` window.
- Build [Bruno's cabin and storage](../README.md#bruno-and-the-log-stores) to start deliveries. All three residents share [footpaths](../README.md#footpaths).
- Use [the forest district controls](../README.md#forest-district) to mark sites for automatic planting.
- Outside God Mode, left-click selects a hex tile when no command is active.
- Clicking the selected hex again (or a short right-click) moves fog-of-war sight there.
- Right-click drag, `WASD`, or arrow keys pan the camera. The mouse wheel zooms.
- `Space` pauses or resumes. `Escape` opens the draggable pause dialog.
- Floating windows (`Lager`, `Bauen`, `Inspektor`) can be dragged by their title bar, raised on click, closed with `×`, and toggled from the top-right bar.

[Back to README](../README.md) · [Game concept](concept.md)
