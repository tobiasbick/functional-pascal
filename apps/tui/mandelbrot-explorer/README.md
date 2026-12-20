# Mandelbrot Explorer

Explore the Mandelbrot set in an interactive terminal. The program draws two
pixels per cell with a half-block glyph and separate foreground and background
colors. The explorer computes rows with `array.GenerateParallel` and writes them to the terminal in order.
The status row shows the center coordinates, view width, and iteration limit.

## Structure

The [terminal host](src/main.fpas) owns the terminal and the `Std.Ui.Mvu`
session. It dispatches events in order and paints once per input batch.
The [explorer library](src/explorer.fpasproj) has three parts for its single screen.

- [Model](src/explorer/model.fpas) stores the viewport and terminal dimensions and maps cells to the complex plane.
- [Update](src/explorer/update.fpas) handles input and returns the next state without terminal I/O.
- [View](src/explorer/view.fpas) calculates colors and builds the output frame.

## Build and run

Use the native FPAS SDK and a terminal that supports 24-bit colors and mouse
reporting. From this directory, build the app and start its executable.

```sh
fpas build mandelbrot-explorer.fpasproj
./mandelbrot-explorer
```

In PowerShell on Windows, run these commands from the same directory.

```powershell
fpas.exe build mandelbrot-explorer.fpasproj
.\mandelbrot-explorer.exe
```

[App project](mandelbrot-explorer.fpasproj) · [App workspace](mandelbrot-explorer.workspace)

## Controls

| Input | Action |
| --- | --- |
| Mouse wheel | Zoom around the pointer. |
| Left click | Center the selected point. |
| Home or `r` | Reset the view to fit the terminal. |
| `q`, Escape, or Ctrl+C | Close the explorer and restore the terminal. |

Resize the terminal to redraw the current view. The picture requires at
least eight columns and four rows. Smaller terminals ignore mouse input.

## Test

From this directory, check the app workspace and run its tests.

```sh
fpas check mandelbrot-explorer.workspace
fpas test mandelbrot-explorer.workspace
```

Set `FPAS_APP_TEST_COMPILER` to an absolute compiler path to select the SDK
for nested builds. By default the tests use `fpas` from `PATH`.

The [update tests](tests/update.fpas) cover exit messages and mouse input while the screen is too small.
The [integration tests](tests/terminal.fpas) build the app in a temporary directory and drive it with
`Std.Test.Terminal`. They check rendering, resize, reset, and exit.
On Linux, they also check mouse zoom, coordinate precision, 24-bit colors,
and terminal restoration.
[Test project](tests/mandelbrot-explorer-tests.fpasproj)
