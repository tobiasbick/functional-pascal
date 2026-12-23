# Applications

Each application has its own workspace, source, tests and instructions.
The SDK workspace excludes these applications. Check and test each one from
its directory with the native FPAS SDK on `PATH`.

| Application | What to try | Workspace |
| --- | --- | --- |
| [GUI Gallery](gui-gallery/README.md) | Explore desktop widgets and compare rendered frames with CUI. | [gui-gallery.workspace](gui-gallery/gui-gallery.workspace) |
| [TUI Gallery](tui-gallery/README.md) | Navigate terminal controls with the keyboard and mouse. | [tui-gallery.workspace](tui-gallery/tui-gallery.workspace) |
| [FPAS Int](fpas-int/README.md) | Compare five fractal families in tabs or split panes. | [fpas-int.workspace](fpas-int/fpas-int.workspace) |
| [FPas Game](fpas-endless-game/README.md) | Explore the animated start screen for an endless cozy island sandbox. | [fpas-endless-game.workspace](fpas-endless-game/fpas-endless-game.workspace) |
| [Fractal Explorer](tui/mandelbrot-explorer/README.md) | Explore five fractals and adjust the Julia constant in a true-color terminal. | [mandelbrot-explorer.workspace](tui/mandelbrot-explorer/mandelbrot-explorer.workspace) |

Use `fpas env` to check the selected SDK. The desktop applications need its
matching CUI shared library. The GUI Gallery pixel tests also need a display
and FFmpeg. See [GUI Gallery tests](gui-gallery/README.md#tests) for headless Linux.

## Check an application outside this checkout

1. Copy the application directory, including its workspace and project files.
   Leave out build outputs, caches and temporary files.
2. From the copy, run `fpas env`. Check that the library and runtime paths
   point to the installed SDK.
3. Run the check and test commands in the application's README. For tests
   that build a child executable, keep the same SDK on `PATH`.

## Organize interactive features

Keep the model, update logic and view for each page or feature together.
Pass the relevant state to the view. Route messages to the owning update
function. The shell coordinates navigation and data shared by several pages.
Keep terminal input, window management and other I/O at the host boundary.
