# FPas Game (fpas-endless-game)

A cozy endless sandbox game built with native FPAS and `Std.Game`.
The game includes an animated title screen, a radius-5 grass hex island with three-state fog of war, and GPU wind sway on visible grass tufts.
It also includes a parchment-and-terracotta in-game UI (`Lager`, `Bauen`, `Inspektor`, speed controls, and pause menu).
Autonomous settlers are planned for the next milestones.

## Run

Run these commands from `apps/fpas-endless-game` with the installed FPAS SDK on `PATH`.

```sh
fpas build --release fpas-endless-game.fpasproj
./fpas-endless-game
```

On Windows PowerShell, run `fpas.exe build --release fpas-endless-game.fpasproj`, then `.\fpas-endless-game.exe`.

Keep the working directory at `apps/fpas-endless-game` so the application loads its `assets/*.png` files.
Pass `--once` to render one frame and exit with a status report.
Add `--play` to start on the island.

## Menu text

The game tries local fonts once at startup. On Windows it tries Arial, Segoe UI and Tahoma in that order.
On Linux it tries DejaVu Sans, Liberation Sans and Noto Sans.
If no suitable face is available, the built-in bitmap displays ASCII text. For example, `Menü` becomes `Menue` and `–10` becomes `-10`.
The parchment skin stays active in both cases. The game includes no font file.

## Controls

- On the title screen, click `Neues Spiel` to enter the grass hex island.
- Left-click a hex tile to select it in `Inspektor`; click it again or short right-click to reveal fog of war around it (hills grant +1 sight, mountains grant +2).
- Right-click and drag, or use `WASD` / arrow keys, to pan the camera; scroll the mouse wheel to zoom; press `Space` to pause or resume.
- Drag floating windows (`Lager`, `Bauen`, `Inspektor`) and dialogs by their title bars.
- Click `×` on a floating window to close it, and use the top-right bar to toggle windows or change speed.
- Press `Escape` to close an open dialog or open the pause menu in game.

## Check and test

```sh
fpas check fpas-endless-game.workspace
fpas test tests/tests.fpasproj
```

The tests run without a display. They check German and English controls at 1280 × 720 and 1920 × 1080.
The local-font test uses an installed face when one is available. The bitmap test always runs.

## Files and documentation

- [Architecture and implementation](docs/README.md)
- [Game concept](docs/concept.md)
- [Workspace](fpas-endless-game.workspace)
- [Program manifest](fpas-endless-game.fpasproj)
- [Library manifest](endless.fpasproj)
- [Test manifest](tests/tests.fpasproj)
- [Entry point](src/main.fpas)
