# Architecture

`fpas-endless-game` uses `Std.Game.Desktop`, `Std.Game.Scene2D`, `Std.Game.Tilemap`, `Std.Game.Ui`, `Std.Graphics.Png` and `Std.Graphics.TrueType`.
The game simulation runs at a fixed 20 Hz tick rate to drive title-screen animations and GPU wind sway on grass hex tiles.
The same clock drives [construction](../README.md#momo-the-builder), [Fips and his cottage](../README.md#fips-the-forester), sapling growth and wind in the trees.

## Modules

| File | Responsibility |
| --- | --- |
| [main.fpas](../src/main.fpas) | Parse CLI flags, load assets, route mouse hex picks and WASD/arrow panning, and launch the window. |
| [composition.fpas](../src/endless/composition.fpas) | Order shadows, terrain details, trees, buildings and residents by their ground positions. |
| [scene/title.fpas](../src/endless/scene/title.fpas) | Draw the title screen. |
| [scene/optics.fpas](../src/endless/scene/optics.fpas) | Assign material parameters and select reflection targets for each water triangle. |
| [scene/surface.fpas](../src/endless/scene/surface.fpas) | Draw the island, shorelines, grass and clouds. |
| [menu/blueprints.fpas](../src/endless/menu/blueprints.fpas) | Draw building outlines and brush marks. |
| [menu/ornaments.fpas](../src/endless/menu/ornaments.fpas) | Make button frames and selection marks. |
| [visual/main.fpas](../visual/main.fpas) | Compare eight rendered scenes with the images in the [visual test project](../visual/visual.fpasproj). |
| [lighting.fpas](../src/endless/lighting.fpas) | Bake ground shadows, selection rings, brush outlines and bloom masks. Place light over each lantern. |
| [menu/enamel.fpas](../src/endless/menu/enamel.fpas) | Shade rounded corners, wood trim and button states for the nine-slice atlas. |
| [menu/art.fpas](../src/endless/menu/art.fpas) | Select tools, building illustrations and illustrated portrait badges. |
| [menu/preview.fpas](../src/endless/menu/preview.fpas) | Use pointer coordinates and placement rules to preview each affected hex. |
| [assets.fpas](../src/endless/assets.fpas) | Decode painted PNGs, build procedural sprites and include the selected font image. |
| [editor.fpas](../src/endless/editor.fpas) | Apply terrain and tree brushes and restore the tiles from one stroke. |
| [forest.fpas](../src/endless/forest.fpas) | Draw tree shadows and crowns in depth order over the finished roads. |
| [forester.fpas](../src/endless/forester.fpas) | Handle player orders, planting, supply trips and patrols. |
| [forester/district.fpas](../src/endless/forester/district.fpas) | Select district cells and find the next clearing or scouting destination. |
| [paths.fpas](../src/endless/paths.fpas) | Track foot traffic and find the lowest-cost routes across known land with Dijkstra's algorithm. |
| [lanes.fpas](../src/endless/lanes.fpas) | Join worn approaches with cubic curves and share their anchors with the walking animation. |
| [trails.fpas](../src/endless/trails.fpas) | Draw sand ribbons with rounded ends. Sample the same curves that residents follow. |
| [builder.fpas](../src/endless/builder.fpas) | Reserve sites, assign jobs, collect logs and open completed buildings. |
| [builder/view.fpas](../src/endless/builder/view.fpas) | Draw Momo, his workshop, scaffolding and progress bars. |
| [menu/builder.fpas](../src/endless/menu/builder.fpas) | Show placement instructions, material costs, current work and waiting sites. |
| [tests/builder.fpas](../tests/builder.fpas) | Check starter supplies, site order, transport, flooding, construction, connections and walking curves. |
| [residents.fpas](../src/endless/residents.fpas) | Share walking positions, sprite geometry, shadows and hit regions. |
| [lumber.fpas](../src/endless/lumber.fpas) | Handle tree maturity, cutting, delivery and storage capacity. |
| [lumber/view.fpas](../src/endless/lumber/view.fpas) | Draw Bruno, the cabin and the log stores. |
| [menu/lumber.fpas](../src/endless/menu/lumber.fpas) | Show job status and stock. |
| [stone.fpas](../src/endless/stone.fpas) | Deliver stone to reachable stores and assign the busiest eligible road section to Pip. |
| [stone/view.fpas](../src/endless/stone/view.fpas) | Draw the quarry, hut and Pip's walking, carrying and paving poses. |
| [menu/stone.fpas](../src/endless/menu/stone.fpas) | Show stone reserves, production and road work. |
| [tests/stone.fpas](../tests/stone.fpas) | Check storage, site order, route changes, paving, speed and controls. |
| [tests/lumber.fpas](../tests/lumber.fpas) | Check harvesting, deliveries, capacity, construction costs, footpaths and worker controls. |
| [forester/view.fpas](../src/endless/forester/view.fpas) | Draw the cottage and resident and expose their screen rectangles for clicks. |
| [menu/forester.fpas](../src/endless/menu/forester.fpas) | Show activity, seedling count and commands. |
| [tests/forester.fpas](../tests/forester.fpas) | Check construction, supply limits, regrowth, orders, route changes, wind and sprite selection. |
| [menu/editor.fpas](../src/endless/menu/editor.fpas) | Build the God Mode palette and map buttons to actions. |
| [tests/editor.fpas](../tests/editor.fpas) | Test brush limits, flooding, undo, tree rendering, fog, picking and the German and English controls. |
| [font.fpas](../src/endless/font.fpas) | Select a local regular face, bake the menu characters and check their coverage. |
| [reference.fpas](../src/endless/reference.fpas) | Set the camera, terrain, paths, stores and residents for the paused village. |
| [tests/reference.fpas](../tests/reference.fpas) | Check the opening layout, road visibility and Bruno's first delivery after play resumes. |
| [model.fpas](../src/endless/model.fpas) | Define `ScreenMode`, `Model`, `Settings`, `Action`, save-slot metadata, and deterministic tick updates. |
| [terrain/region.fpas](../src/endless/terrain/region.fpas) | Generate a repeatable 10 × 10 region from the seed, region coordinates and water share. |
| [tests/expansion.fpas](../tests/expansion.fpas) | Check distant picking, editing, region generation, exploration and separate road counters. |
| [terrain.fpas](../src/endless/terrain.fpas) | Generate connected land, water and walkable hills from a seed and water percentage. |
| [tests/terrain.fpas](../tests/terrain.fpas) | Check elevation shares, seed replay, settings and paths across generated land. |
| [world.fpas](../src/endless/world.fpas) | Track explored terrain, player and resident sight, camera movement and the visible hex window. |
| [theme.fpas](../src/endless/theme.fpas) | Combine the nine-slice parchment skin, colors and selected typeface in `Std.Game.Ui.Theme`. |
| [scenery.fpas](../src/endless/scenery.fpas) | Place shrubs, wildflowers and stones on visible tiles. |
| [scene.fpas](../src/endless/scene.fpas) | Build the title scene or the playing hex-island scene with fog of war and wind-swaying grass tufts. |
| [hud.fpas](../src/endless/hud.fpas) | Build the floating in-game `Lager`, `Bauen`, and `Inspektor` windows, top-right speed bar, and modal pause dialog. |
| [menu/state.fpas](../src/endless/menu/state.fpas) | Keep the startup theme in the view callback and handle menu, HUD and dialog signals. |
| [menu/view.fpas](../src/endless/menu/view.fpas) | Switch between the start screen and in-game HUD pages and attach shared modal dialogs. |
| [menu/bitmap.fpas](../src/endless/menu/bitmap.fpas) | Convert labels, tips and list rows to printable ASCII for bitmap display. |
| [tests/menu.fpas](../tests/menu.fpas) | Verify simulation ticks, settings limits, title dialogs, asset loading, and title animations headlessly. |
| [tests/typography.fpas](../tests/typography.fpas) | Check coverage, text bounds, centered buttons, tips, title bars, list rows and sprite counts in both languages and sizes. |
| [tests/world.fpas](../tests/world.fpas) | Verify the starting valley, fog, camera movement, wind, map picking and HUD layout. |

## World generation

The first 91 hexes form the starting valley. The world keeps terrain that players or residents explore, select or edit.
Each sight source reveals a surrounding ring and keeps one more hidden ring for route planning.
The renderer builds a temporary window around the camera. Moving the camera alone leaves exploration unchanged.

The editor samples each new region from the world seed. Region boundaries use floor division, including at negative coordinates.
Dry border cells connect neighboring regions. Exploration and brush strokes retain existing edits and building entrances.
Each road key combines the smaller endpoint ID with one of three forward directions.

## Lighting and reflections

The island uses one material per surface. Rock and paving have stronger relief than grass and fabric.
The GPU estimates surface normals from the painted texture. Water uses two moving wave phases in world coordinates.
The phases stay aligned when you move or zoom the camera.

For each water triangle, the game selects nearby upright trees, buildings and residents.
It submits the candidates from far to near. The fragment shader traces a reflected ray against each candidate plane.
The texture alpha leaves gaps between branches and around roofs. Water props and foam draw over the result.
The ray pass uses the same visible cards as the main scene and adds no picking regions.

## Font selection

`Font.Load` tries the [local families](../README.md#menu-text) in order.
For each available face it requests printable ASCII, U+00A0 through U+00FF and U+2013.
It uses the largest whole size from 16 through 18 pixels per em that keeps each line at most 23 pixels high.
Two lines then fit under each building illustration. The font must have space advance and visible menu characters.

`Ui.FromAtlas` returns the `ui-font` asset and matching metrics.
The font uses a signed distance field. The game increases stroke weight without changing advances. Linear sampling applies to the font, skin, painted scenery and tool icons.
`Assets.LoadAll` and `Theme.Cozy` use the same selection. The simulation owns no font data.
If loading fails, the game omits the texture and uses a bitmap scale of two. Display substitutions leave saved names unchanged.
The desktop uploads its bitmap for text and solid fills in either case.
With `--once`, expect 38 uploads with a local font or 37 with the bitmap alone.

## Assets

All PNG assets load relative to the application directory using sRGB straight-alpha RGBA8 pixels.
For a missing or invalid PNG, generate an image with the expected sheet dimensions.
This keeps every sprite and skin source rectangle inside the texture.
The [menu tests](../tests/menu.fpas) prepare a full title frame with an empty asset search path.

- `assets/meadow-terrain.png` covers the land with a continuous yellow-green meadow. The hex grid is a separate overlay.
- `assets/cliff-wall.png` supplies the grass fringe and soil layers on exposed front edges. The visible depth depends on the height difference between tiles.
- `assets/water-terrain.png` supplies the turquoise pond surface. The mesh shader varies the brightness of moving highlights.
- `assets/water-props.png` supplies the fish that swim at different depths.
- `assets/cloud-terrain.png` covers the unexplored hexes with a continuous cloud bank.
- `assets/mist.png` covers the edge of the explored land.
- `assets/frames.png` supplies the supply counter, dock and resident card.
- `assets/carriers.png` supplies the walking poses with logs.
- `assets/stone.png` contains the quarry, hut, stone stack and six poses for Pip. The renderer samples three rows of three cells.
- `assets/momo.png` contains eight poses for the builder in two rows of four `443×443` cells.
- `assets/builder.png` contains the workshop and scaffolding in two `887×887` cells.
- `assets/bruno.png` contains eight poses for the woodcutter. Each cell measures `443×443` pixels.
- `assets/timber.png` contains the cabin and storehouse in two `887×887` cells.
- `assets/forester-home.png` contains the cottage. Smoke rises from the chimney after construction.
- `assets/forester.png` contains eight poses in two rows of four `443×443` cells. The top row includes eye contact, a wave and two strides.
- `assets/portraits.png` contains three `724×724` portraits for the resident cards.
- `assets/woodland.png` supplies rocks, flowering shrubs, pond stones and wildflowers.
- `assets/grove.png` contains four trees, daisies, grass, lilies and reeds. The crowns move in the wind while the roots stay fixed.
- `assets/tools.png` contains sixteen icons for the toolbar, residents and brush previews.

## Controls

- On the start screen, `Neues Spiel` starts a new world.
- Press `G` to toggle [God Mode](../README.md#god-mode). The editor uses the actual terrain height for picking, including previously hidden tiles.
- Choose sites for [Momo to build](../README.md#momo-the-builder) from the `Bauen` window.
- Build [Bruno's cabin and storage](../README.md#bruno-and-the-log-stores) to start deliveries. All four residents share [footpaths](../README.md#footpaths).
- Place a [quarry and Pip's hut](../README.md#stone-and-paving) to start automatic paving.
- Use [the forest district controls](../README.md#forest-district) to mark sites for automatic planting.
- Outside God Mode, left-click selects a hex tile when no command is active.
- Clicking the selected hex again (or a short right-click) moves fog-of-war sight there.
- Right-click drag, `WASD`, or arrow keys pan the camera. The mouse wheel zooms. Press `H` to return to the start.
- `Space` pauses or resumes. `Escape` opens the draggable pause dialog.
- Floating windows (`Lager`, `Inspektor`) can be dragged by their title bar, raised on click, closed with `×`, and toggled from the dock or the magnifier.

[Back to README](../README.md) · [Game concept](concept.md)
