# FPas Game (fpas-endless-game)

A cozy endless sandbox game built with native FPAS and `Std.Game`.
The current release implements the animated title screen, main menu, load dialog, settings dialog, and credits dialog.
Gameplay is planned for the next milestones.

## Run

Run these commands from `apps/fpas-endless-game` with the installed FPAS SDK on `PATH`.

```sh
fpas build --release fpas-endless-game.fpasproj
./fpas-endless-game
```

On Windows PowerShell, run `fpas.exe build --release fpas-endless-game.fpasproj`, then `.\fpas-endless-game.exe`.

Keep the working directory at `apps/fpas-endless-game` so the application loads `assets/title-backdrop.png`.
Pass `--once` to render one frame and exit with a status report.

## Controls

- Use the mouse to hover and click menu buttons.
- Press `Tab` or `Shift+Tab` to move focus between controls.
- Press `Enter` or `Space` to activate the focused button.
- Press `Escape` to close an open dialog.

## Check and test

```sh
fpas check fpas-endless-game.workspace
fpas test tests/tests.fpasproj
```

The tests run without a display.

## Files and documentation

- [Architecture and implementation](docs/README.md)
- [Game concept](docs/concept.md)
- [Workspace](fpas-endless-game.workspace)
- [Program manifest](fpas-endless-game.fpasproj)
- [Library manifest](endless.fpasproj)
- [Test manifest](tests/tests.fpasproj)
- [Entry point](src/main.fpas)
