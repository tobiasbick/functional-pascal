# FPas-Sweeper documentation

The [application README](../README.md) shows the Light appearance and gives the
build and launch commands. The [solution](../fpas-sweeper.slnx) owns the desktop
app, game library and tests.

## Game model

| Difficulty | Width × height | Mines |
| --- | --- | --- |
| Easy | 8 × 8 | 10 |
| Medium | 12 × 12 | 28 |
| Hard | 16 × 16 | 56 |
| Custom | 5–24 per side | One per six cells, rounded down |

The first reveal is safe. Its immediate neighbours are also safe when the board
has room for all the mines outside that area. A number counts the mines in the
eight surrounding positions. Revealing a zero opens the surrounding safe area
until it reaches numbered tiles or flags. Flags prevent reveal and decrease
the displayed mine estimate.

Opening every safe tile wins and marks all remaining mines. Opening a mine
ends the round and shows mines and incorrect flags. Starting a new game uses
the selected difficulty and dimensions.

The [game library project](../src/FpasSweeper.Game/FpasSweeper.Game.fpasproj)
keeps the [board rules](../src/FpasSweeper.Game/Board.fpas) independent of the GUI.
A seed and first reveal determine mine placement, so the
[tests](../tests/README.md) can exercise the public game states deterministically.

## Desktop UI

The [desktop project](../src/FpasSweeper/FpasSweeper.fpasproj) starts in
[main.fpas](../src/FpasSweeper/main.fpas). [State.fpas](../src/FpasSweeper/State.fpas)
defines the MVU model and typed messages.
[Update.fpas](../src/FpasSweeper/Update.fpas) applies player actions and manages
a cancellable clock that starts on the first reveal and stops when the round
ends or resets. A flag placed before the first reveal leaves the clock at zero.

[View.fpas](../src/FpasSweeper/View.fpas) uses native CUI controls for difficulty,
dimensions, actions and appearance. Native metric tiles display the round
clock and estimated mines left. CUI sizes the board beside the settings pane.

On Windows, drag the title bar to move the window. On Linux, the desktop
draws the system title bar.

[BoardView.fpas](../src/FpasSweeper/BoardView.fpas) paints the tiles with native
theme colors and CUI glyphs. The board uses the same grid geometry for painting
and pointer input. The canvas sends reveal on a left click and toggles a flag
on a right click. Focus the canvas to use the keyboard controls.

## Distribution

Run the repository's [FPAS distribution](../../../docs/build/distribution.md#build-and-deliver)
to prepare the matching SDK and CUI packages. Run the app's
[dist.ps1](../dist.ps1) on Windows x64 or `sh` [dist.sh](../dist.sh) on Linux x64.
The scripts publish the game with Native AOT into the repository's `bin/`.

The Windows executable is `bin/fpas-sweeper.exe`. It embeds the
[Windows icon](../packaging/windows/FpasSweeper.ico) and sets the window title to
**FPas-Sweeper**.

The Linux executable is `bin/fpas-sweeper`. The
[desktop launcher](../packaging/linux/io.github.tobiasbick.FpasSweeper.desktop)
and [SVG icon](../packaging/linux/io.github.tobiasbick.FpasSweeper.svg) are under
`bin/share/`. To add a menu entry, install the `applications/` and `icons/`
directories there under `${XDG_DATA_HOME:-$HOME/.local/share}`. Put `bin/` on the
desktop session's `PATH` so the launcher can find the game.
