# Architecture

`fpas-endless-game` uses `Std.Game.Desktop`, `Std.Game.Scene2D`, `Std.Game.Ui`, and `Std.Graphics.Png`.
The game simulation runs at a fixed 20 Hz tick rate to animate the start-screen backdrop smoothly.
No gameplay loop is active yet.

## Modules

| File | Responsibility |
| --- | --- |
| [main.fpas](../src/main.fpas) | Parse CLI flags, load assets, configure `Desktop.Options`, and launch the window. |
| [assets.fpas](../src/endless/assets.fpas) | Decode `assets/title-backdrop.png` and create procedural cloud, sparkle, and smoke sprites. |
| [model.fpas](../src/endless/model.fpas) | Define `Model`, `Settings`, `Action`, save-slot metadata, and deterministic tick updates. |
| [theme.fpas](../src/endless/theme.fpas) | Provide the warm storybook `Std.Game.Ui.Theme` matching the floating hex diorama style. |
| [scene.fpas](../src/endless/scene.fpas) | Build the layered `Std.Game.Scene2D.Scene` with drifting clouds, water sparkles, and rising smoke. |
| [menu/state.fpas](../src/endless/menu/state.fpas) | Handle menu button signals, dialog transitions, settings changes, and clean exit requests. |
| [menu/view.fpas](../src/endless/menu/view.fpas) | Build the `Std.Game.Ui.Page` for the title panel and modal dialogs. |
| [tests/menu.fpas](../tests/menu.fpas) | Verify simulation ticks, settings limits, dialog flows, scene layout, and UI validation headlessly. |

## Assets

The start screen loads `assets/title-backdrop.png` relative to the application directory.
The image uses sRGB straight-alpha RGBA8 pixels after decoding with `Std.Graphics.Png.Decode`.
If the file is missing, the application falls back to a painted procedural sky-and-island image so startup stays reliable.

## Dialogs

The title screen displays a floating main menu on the calm left side of the backdrop.
Modal dialogs block background input using `Std.Game.Ui` focus capture:

- `Start` opens a status dialog explaining that the island world is planned for the next step.
- `Fortsetzen` stays disabled until a save slot exists.
- `Laden` opens a dialog listing three empty save slots.
- `Einstellungen` opens settings for music volume, sound effects volume, VSync, hex grid overlay, and language.
- `Credits` opens project attribution.
- `Beenden` requests a clean window close.

[Back to README](../README.md) · [Game concept](concept.md)
