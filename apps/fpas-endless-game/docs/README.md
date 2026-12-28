# Architecture

`fpas-endless-game` uses `Std.Game.Desktop`, `Std.Game.Scene2D`, `Std.Game.Tilemap`, `Std.Game.Ui`, `Std.Graphics.Png` and `Std.Graphics.TrueType`.
The game simulation runs at a fixed 20 Hz tick rate to drive title-screen animations and GPU wind sway on grass hex tiles.
No autonomous agent loop is active yet.

## Modules

| File | Responsibility |
| --- | --- |
| [main.fpas](../src/main.fpas) | Parse CLI flags, load assets, route mouse hex picks and WASD/arrow panning, and launch the window. |
| [assets.fpas](../src/endless/assets.fpas) | Decode painted PNGs, build procedural sprites and include the selected font image. |
| [font.fpas](../src/endless/font.fpas) | Select a local regular face, bake the menu characters and check their coverage. |
| [model.fpas](../src/endless/model.fpas) | Define `ScreenMode`, `Model`, `Settings`, `Action`, save-slot metadata, and deterministic tick updates. |
| [world.fpas](../src/endless/world.fpas) | Define the radius-5 `Shape.Flat` grass hex island (91 tiles), three-state fog of war, `RevealAround`, and camera clamping. |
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
- `assets/meadow-terrain.png` holds a seamless `1024x1024` hand-inked sunny meadow texture matching `title-backdrop.png` (`0..+3`).
- `assets/cliff-wall.png` holds a `1024x512` layered soil cliff wall with overhanging grass lip, roots, and pebbles drawn along plateau front edges.
- `assets/water-terrain.png` holds a seamless `1024x1024` luminous turquoise pond texture matching `title-backdrop.png` (`-3..-1`).
- `assets/water-props.png` holds four `48x48` hand-painted pond/sea props (koi, fish school, lily pad, wave crest) drawn sparsely on visible water tiles.
- `assets/cloud-terrain.png` holds a seamless `512x512` hand-painted cloud-sea texture mapped across unexplored (`Hidden`) fog-of-war hex triangles.
- `assets/grass-tuft.png` holds four `48x40` hand-painted grass and wildflower tufts swayed in the GPU vertex shader on `Visible` land tiles.

## Controls

- On the start screen, `Neues Spiel` enters the live grass hex island.
- Left-click selects a hex tile.
- Clicking the selected hex again (or a short right-click) moves fog-of-war sight there.
- Right-click drag, `WASD`, or arrow keys pan the camera. The mouse wheel zooms.
- `Space` pauses or resumes. `Escape` opens the draggable pause dialog.
- Floating windows (`Lager`, `Bauen`, `Inspektor`) can be dragged by their title bar, raised on click, closed with `×`, and toggled from the top-right bar.

[Back to README](../README.md) · [Game concept](concept.md)
