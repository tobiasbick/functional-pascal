# Title bar example

The example opens a window with `Desktop.Options.CustomTitleBar` and draws two
[title bar](../../../../docs/ui/gui/app-chrome/title-bar.md) segments. The
sidebar segment shows the app's name. The main segment shows the folder name
and a theme button.

Build and run the example with the local FPAS SDK:

```sh
dotnet run --project examples/ui/gui/title-bar/TitleBarApp.fpasproj
```

On Windows, the bars replace the system caption. Use the example to check the
native frame:

1. Drag either segment to move the window.
2. Double-click a segment to maximize or restore the window.
3. Hover over the maximize button to open the snap layouts.
4. Drag an edge or a corner to resize the window.
5. Switch the theme and check that the frame follows it.

On other platforms, the system keeps its title bar. The bars then have no
window buttons and do not move the window.

## See also

- [Window state and placement](../../../../docs/ui/gui/app-chrome/window.md)
- [App chrome](../../../../docs/ui/gui/app-chrome/README.md)

## Source files

- `examples/ui/gui/title-bar/`
  - [TitleBarApp.fpasproj](TitleBarApp.fpasproj)
  - [main.fpas](main.fpas)
