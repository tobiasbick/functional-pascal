# Fractal Explorer

Explore Mandelbrot, Julia, Burning Ship, Tricorn and the Newton basins of `z³ − 1`.
Use an 80 × 25 terminal for the family list, a 62 × 17 image and the full status panel.
The panel shows the center, palette, iteration limit, zoom and render state.
For Julia, it also shows the complex constant.

Press Down and Enter to open Julia. Press Tab to focus the image.
Use the arrow keys to pan. Press W to change the pattern, then R to reset it.

## Structure

The [terminal host](src/main.fpas) owns the `Std.Ui.Mvu` session and its background runner.
It processes input in batches and presents changed cells with `Std.Ui.Tui.Frames`.
The [explorer library](src/explorer.fpasproj) contains four units.

- [Model](src/explorer/model.fpas) defines the cameras, plot bounds and sample spacing.
- [Update](src/explorer/update.fpas) routes input and replaces the render job when the camera or terminal size changes.
- [Rendering](src/explorer/rendering.fpas) computes each row with `array.GenerateParallel` as packed RGB values before materializing half-block cells.
- [View](src/explorer/view.fpas) combines the last complete image with the family list, status panel and help.

## Build and run

Use the native FPAS SDK and a terminal that supports 24-bit colors and mouse
reporting. From this directory, build the app and start its executable.

```sh
fpas build --release mandelbrot-explorer.fpasproj
./mandelbrot-explorer
```

In PowerShell on Windows, run these commands from the same directory.

```powershell
fpas.exe build --release mandelbrot-explorer.fpasproj
.\mandelbrot-explorer.exe
```

[App project](mandelbrot-explorer.fpasproj) · [App workspace](mandelbrot-explorer.workspace)

## Controls

| Input | Action |
| --- | --- |
| Up or Down in the list | Browse families without changing the image. |
| Enter or left click in the list | Select a family. A different family opens at its initial view. |
| Tab or Shift+Tab | Switch between the list and the image. |
| Arrow keys in the image | Pan by 14% of the visible width or height. |
| Left click in the image | Center the selected point and focus the image. |
| Mouse wheel in the image | Zoom around the pointer. |
| `+` or `-` | Zoom around the center. Each step changes magnification by a factor of 1.25. |
| Page Up or Page Down in the image | Change the iteration limit by 32 within the range 32 to 2048. |
| `1`, `2` or `3` | Select Deep Ocean, Ember or Aurora. Newton uses fixed colors for its three roots. |
| `A` or `D` in Julia | Decrease or increase the real part of the constant by 0.02. |
| `W` or `S` in Julia | Increase or decrease the imaginary part by 0.02. |
| `R`, Home or middle click in the image | Restore the initial camera, palette and iteration limit of the active family. |
| `H` | Open help. Escape closes help and restores focus. |
| `Q`, Ctrl+C or Escape outside help | Close the explorer and restore the terminal. |

Zoom ranges from 0.25× to 1,000,000×. Resizing preserves the camera.
Below 48 columns or 13 rows, the explorer shows a compact status row.
Use Tab to switch focus and the keyboard to select a family in this layout.
Below eight columns or four rows, the explorer pauses rendering until the terminal grows.

## Test

From this directory, check the app workspace and run its tests.

```sh
fpas check mandelbrot-explorer.workspace
fpas test mandelbrot-explorer.workspace
```

Set `FPAS_APP_TEST_COMPILER` to an absolute compiler path to select the SDK
for nested builds. By default the tests use `fpas` from `PATH`.

The [model tests](tests/model.fpas) check the families, initial cameras, plot bounds and sample spacing.
The [rendering tests](tests/rendering.fpas) check half-block cells, palettes, interior checks, symmetry, Julia constants, Newton singularity handling and extreme limits.
The [update tests](tests/update.fpas) check navigation, camera limits, pointer coordinates, help blocking and replacement or cancellation of render jobs.
The [frame tests](tests/view.fpas) check all five families, full, compact and tiny layouts, focus styling, help and the three Newton root colors.
The [terminal test](tests/terminal.fpas) builds the app and drives it with `Std.Test.Terminal`.
It checks keyboard controls, all five families, help, resize and exit.
On Linux and FreeBSD, it also checks mouse input, 24-bit colors and terminal restoration.
[Test project](tests/mandelbrot-explorer-tests.fpasproj)
