# Terminal frames

Import `uses Std.Ui.Tui.Frames as Frames;`. `Render(View, Viewport, Focus)`
lays out a [view](layout.md) in the given terminal dimensions. It returns a
detached frame and needs no live terminal. `Focus` is `None` or the stable ID
of an enabled visible button or link.

## Inspect a frame

Use `Size`, `CellAt`, `Line`, and `Controls` to inspect the frame. Coordinates
start at zero. A wide grapheme takes two cells. The second cell has zero width
and empty text. `Line` returns the complete text of a row, with its trailing
spaces. Positions or row numbers outside the frame return `None`.

A frame can contain up to one million cells and 32767 cells along each axis.
An axis of zero gives an empty frame. `Render` reports an error for an invalid
size, a tree nested more than 256 levels from its root, or duplicate visible
control IDs.

## Route input and present the frame

Use the [terminal host](host.md) to handle focus, input, and resize in
an MVU application. For a custom loop, use the frame operations below.

`NextFocus` moves through enabled visible buttons and links in layout order. It wraps
in both directions. Use `Hit` to find an enabled control at a pointer position
and `Activate` to obtain the message associated with a control ID. Send that
message through [`Std.Ui.Mvu`](../mvu.md) and render the updated view.

A link must display at least one complete grapheme to receive focus.
If a wide grapheme does not fit, the blank cell at the edge is outside the link.

## Terminal output

The [terminal host](host.md) manages double buffering for each session.
For a custom loop, create `var Front: Frames.Buffer := Frames.Buffer();` once per terminal.
After each render, call `Frames.Present(Session, var Front, Picture)` with the new frame.
On a resize event, render the view again with the new dimensions to reflow its layout.

The first call clears the screen and writes the visible frame.
If the terminal or frame changes size, the next call repeats this full redraw.
Otherwise, the presenter compares the new grid with the grid in `Front`.
The presenter writes adjacent changed cells together and retains the new grid in `Front`.
It encodes ANSI bytes directly and omits repeated attributes when only foreground or background colors change.
If all visible text, cell widths and styles match, it writes nothing.
A wide grapheme that crosses the right edge appears as a styled blank.

If another writer changes the screen, assign `Frames.Buffer()` to `Front` before the next call.
To obtain the ANSI text without writing to a terminal, call `Frames.Encode(var Front, Picture, Window)`.
Pass the terminal dimensions as `Window`. This call also updates `Front`.

## Terminal example

The example shows side-by-side panels on a wide terminal and stacked panels
on a narrow terminal. Use Tab or Shift+Tab to move focus. Activate a button
with Enter, Space, or a left click. Press `q` to exit.

```sh
bin/fpas build examples/std/ui/tui/layout.fpas ./layout
./layout
```

On Windows, run `bin\fpas.exe build examples\std\ui\tui\layout.fpas .\layout.exe`, then `.\layout.exe`.

[MVU layout example](../../../../../examples/std/ui/tui/layout.fpas)

## Tests

```sh
bin/fpas test tests/fpas/std/ui/tui-tests.fpasproj
bin/fpas test --filter TerminalLayout tests/native/native-tests.fpasproj
```

The headless tests check cells, styles, bounds, focus and ANSI output.
The terminal tests check partial updates, activation, keyboard focus, resize and clean exit.

[Frame renderer and presenter](../../../../../src/fpas/std/ui/tui/frames.fpas) ·
[Terminal output encoder](../../../../../src/fpas/std/ui/tui/output.fpas) ·
[Headless frame tests](../../../../../tests/fpas/std/ui/tui/frames.fpas) ·
[Terminal output tests](../../../../../tests/fpas/std/ui/tui/output.fpas) ·
[Terminal layout tests](../../../../../tests/native/process/terminalexamples.fpas)
