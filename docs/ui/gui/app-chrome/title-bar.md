# Title bar

An app can draw the top row of its window itself, with a search field or
other controls beside the window buttons. Available in **GUI**.

The gallery shows a segment over a sidebar and a main segment with three
tools. The gallery keeps the system frame, so its bars have no window buttons.
The [title bar example](../../../../examples/ui/gui/title-bar/README.md) opens
a window with `CustomTitleBar`.

![Title bar with a sidebar segment in the FPAS gallery](images/title-bar.png)

## Example

```pascal
unit Docs.Ui.AppChrome.TitleBar;

uses Fpas.Ui.Elements as E;
uses Fpas.Ui.Widgets.Actions.Buttons as B;
uses Fpas.Ui.Widgets.Desktop.TitleBars as W;
uses Fpas.Ui.Widgets.Inputs.SearchFields as S;

// Shows the app's name and a search field in the title bar.
// ## Parameters
// - `Query`: Current search text.
// ## Returns
// A title bar that maps each search edit to the new text.
public function View(Query: string): E.Element of string;
begin
  return W.TitleBar of string('title', [
    S.SearchField of string('find', Query, function(Value: string): string => Value,
      new S.Options(ControlSize := B.Size.Small)),
    E.Spacer of string()
  ], new W.Options(Title := 'Notes'));
end function;

end unit;
```

Open the window with `Desktop.Options.CustomTitleBar` set to `true` to
replace the Windows caption with this bar. Draw a title bar in every view
of such a window: without it the window has no caption to move it by.
Send `Windows.SetCustomTitleBar` to switch an open Windows window between
the system caption and this bar. `Windows.Info.CustomTitleBar` reports the
current choice.

## Options and defaults

| Option | Default or requirement |
| --- | --- |
| `Children` | The app's controls after the title, in a row. Use `B.Size.Small` controls and `E.Spacer` to push later controls to the end. |
| `Icon` | Empty. A CUI glyph before the title, in the accent color. |
| `Title` | Empty. The app's or the document's name. |
| `Border` | `true`. Set `false` to omit the hairline under the bar. |
| `WindowButtons` | `true`. Set `false` on a segment over a sidebar; the main segment keeps the window buttons. |

## Interaction

The bar is 40 logical units high. Its empty space and the title move the
window, and a double click there maximizes or restores it. The controls stay
controls, and while one is pressed the bar does not move the window.

On Windows with `CustomTitleBar`, the bar ends with minimize, maximize or
restore, and close. Close turns red under the pointer, a fixed-size window has
no maximize button, and the window buttons are not in the Tab order. While
the window is in the background, the title and the window buttons dim.
Everywhere else, and without `CustomTitleBar`, the system keeps its title bar
and this is the same bar without window buttons.

A sidebar can reach up into the title bar: give the sidebar's column a
segment of its own with `WindowButtons := false`, and put the main segment at
the top of the content beside it. Each segment moves the window; CUI supports
up to four segments in a view.

The `title-bar` snapshot reports the title as its label.

## Verification

The gallery test checks both segments and their tools at 1100 and 550 logical units.
The Windows desktop check covers dragging from both segments and resizing at the top edge.
It also checks the window shadow and the snap layouts menu over the maximize button.

## See also

- [CUI widget inventory](../../../cui-widget-inventory.md#cui_title_bar)
- [Widget API and types](../../../../src/Fpas.Ui/Widgets/Desktop/TitleBars.fpas)
- [Gallery example](../../../../examples/ui/gui/gallery/Pages/Desktop/TitleBar.fpas)
- [Title bar example](../../../../examples/ui/gui/title-bar/main.fpas)
- [Window state and placement](window.md)
- [Chapter index](README.md)

## Source files

- `examples/ui/gui/gallery/Pages/Desktop/`
  - [TitleBar.fpas](../../../../examples/ui/gui/gallery/Pages/Desktop/TitleBar.fpas)
- `src/Fpas.Ui.Gui/Internal/Widgets/Desktop/`
  - [TitleBar.fpas](../../../../src/Fpas.Ui.Gui/Internal/Widgets/Desktop/TitleBar.fpas)
- `src/Fpas.Ui.Gui.Cui/Interop/Desktop/`
  - [NativeMethods.TitleBar.cs](../../../../src/Fpas.Ui.Gui.Cui/Interop/Desktop/NativeMethods.TitleBar.cs)
- `src/Fpas.Ui.Gui.Cui/Widgets/Desktop/`
  - [CuiWindow.TitleBar.cs](../../../../src/Fpas.Ui.Gui.Cui/Widgets/Desktop/CuiWindow.TitleBar.cs)
- `src/Fpas.Ui.Gui.Cui/native/widgets/desktop/`
  - [title_bar.c](../../../../src/Fpas.Ui.Gui.Cui/native/widgets/desktop/title_bar.c)
  - [title_bar.h](../../../../src/Fpas.Ui.Gui.Cui/native/widgets/desktop/title_bar.h)
- `tests/Fpas.Ui.Gui.Cui.Tests/Windowing/`
  - [CuiTitleBarFrameTests.cs](../../../../tests/Fpas.Ui.Gui.Cui.Tests/Windowing/CuiTitleBarFrameTests.cs)
- [Title bar gallery test](../../../../tests/Fixtures/gui-host/TitleBarContract.fpas)
