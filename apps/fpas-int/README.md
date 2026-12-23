# FPAS Int

Explore Mandelbrot, Julia, Burning Ship, Tricorn and Newton basins in independent views.
Choose **File → New Fractal** to add a tab. Drag a tab to the side to compare views.
Each view has its own toolbar, fractal selector and properties.

![FPAS Int with the Mandelbrot set and pixel dimensions on Linux](docs/mandelbrot.png)

## Run

Use the native FPAS SDK with the matching standard library and CUI shared library.
Run this command from this directory with `fpas` on your path.

```sh
fpas build --release fpas-int.fpasproj
./fpas-int
```

On Windows PowerShell, run `fpas.exe build --release fpas-int.fpasproj`, then `.\fpas-int.exe`.

On Windows, the application places the menus and window controls in a custom title bar.
On Linux, the window manager keeps its frame and the application draws the menu row below it.

## Check and test

```sh
fpas check fpas-int.workspace
fpas test tests/tests.fpasproj
```

The tests run without a display. The app has its own [workspace](fpas-int.workspace),
[program](fpas-int.fpasproj), [library](fractal.fpasproj) and [test project](tests/tests.fpasproj).

[Controls and rendering](docs/mandelbrot.md) · [Entry point](src/main.fpas)
