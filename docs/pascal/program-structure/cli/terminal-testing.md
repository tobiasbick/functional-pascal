# Terminal tests

Use `Std.Test.Terminal` in a test unit to drive an executable through a private
pseudoterminal. The test runs with `fpas test` on Linux or on Windows with ConPTY.
It needs no visible terminal window.

## A complete test

Create these three files in one directory.

```text
ready-demo/
  ready.fpas
  readytests.fpas
  ready-tests.fpasproj
```

Save this program as `ready.fpas`.

```pascal
program ReadyDemo;

uses Std.Console as Console;
uses Std.Ui.Tui as Tui;

begin
  using const Session: Console.Terminal := Console.OpenTerminal().Unwrap();
  discard Tui.Clear(Session).Unwrap();
  discard Tui.Draw(Session, Console.Cell(Column := 0, Row := 0), 'ready', Tui.Style()).Unwrap();

  while true do
    case Console.ReadEvent(Session, 1000).Unwrap() of
      when Some(Console.Event.TextEntered('q', _)), Some(Console.Event.InputClosed):
        break;
      when Some(_), None:
        null;
    end case;
  end while;
end;

end program;

```

Save this test unit as `readytests.fpas`. A unit name must match its file path.

```pascal
unit ReadyTests;

uses Std.Process.Child as Child;
uses Std.Test as Test;
uses Std.Test.Terminal as Terminal;

@Test.Fact
procedure ShowsReadyAndQuits();
begin
  var Screen: Terminal.Observation := Terminal.Observe(32, 5, 5000);
  using const Session: Terminal.Handle := Terminal.Start(
    './ready.exe', [], Child.StartOptions(), Screen
  ).Unwrap();

  Terminal.ExpectLine(Session, var Screen, 0, 'ready');
  Terminal.TypeText(Session, var Screen, 'q');
  Terminal.ExpectExit(Session, var Screen, 0);
end procedure;

end unit;

```

Save this complete [test project](testing.md) as `ready-tests.fpasproj`.

```json
{
  "version": 1,
  "name": "ready-tests",
  "kind": "tests",
  "namespaces": ["ReadyTests"]
}
```

By default, FPAS uses the manifest directory as the source root.
`ReadyTests` selects `readytests.fpas` and units under `readytests/`.
FPAS discovers annotated tests in those units. Omit `entry` and `entries`.
The manifest does not accept `sources`, `files`, or `include`.

Run these commands from `ready-demo/`. The test starts `./ready.exe` from the manifest directory.

```sh
fpas build ready.fpas ./ready.exe
fpas test --list ready-tests.fpasproj
fpas test ready-tests.fpasproj
```

The test run prints `PASS ReadyTests.ShowsReadyAndQuits`.

## A separate test directory

The test case starts in the **test manifest directory**. `root` selects source files.
The shell directory, application manifest, and build cache do not select the case's working directory.

Use this alternative layout for the same example.

```text
ready-demo/
  ready.fpas
  app.exe
  tests/
    tests.fpasproj
    ready.fpas
```

Keep the program above in `ready.fpas`. Save the test unit above as `tests/ready.fpas`.
Change its declaration to `unit Tests.Ready;`. In `Terminal.Start`, replace `'./ready.exe'` with `'../app.exe'`.
Save `tests/tests.fpasproj` with these contents.

```json
{
  "version": 1,
  "name": "ready-tests",
  "kind": "tests",
  "root": "..",
  "namespaces": ["Tests"]
}
```

Run these commands from `ready-demo/`. The build gives the executable the explicit name `app.exe` on both platforms.

```sh
fpas build ready.fpas ./app.exe
fpas test tests/tests.fpasproj
```

Expect `PASS Tests.Ready.ShowsReadyAndQuits`. If the launch reports `NotFound`, check the build status and path.
In the `Unwrap` diagnostic, compare the requested executable, working directory, and resolved path.
For this layout, `./app.exe` would point inside `tests/`. Use `../app.exe` to reach `ready-demo/app.exe`.
With `Child.StartOptions()`, the child inherits the test directory.
When you set `WorkingDirectory` explicitly, use an absolute executable path for consistent behavior across platforms.

## Input

Make one `Observation` per child with `Observe(Columns, Rows, TimeoutMs)`.
Pass it to `Start` for the initial size. Keep the handle in a `using const`
binding to release the child and its process tree when the test ends.

| Routine | Behavior |
| --- | --- |
| `Send` | Send a typed `Console.Event`. Use `KeyPressed` for special keys and `TextEntered` for a typed character or Ctrl-letter chord. |
| `TypeText` | Send a UTF-8 string to the child. |
| `Click` | Send mouse down and up at the given cell. |
| `Resize` | Change the terminal size. Sending `Console.Event.Resized` has the same effect. |

For a wheel notch, send `Console.Event.MouseWheel` with `120` for up or
`-120` for down. To drag, send `MouseDown`, `MouseMoved`, and `MouseUp`.
Mouse coordinates are zero-based. The child terminal must
enable mouse reporting. Mouse input is verified on Linux. Pseudoterminals
share input and output and report an assertion failure for `InputClosed`.
Send Escape, Enter, and Backspace without modifiers. A modified Tab requires Shift.

## Screen model

Assertions wait for the screen to match or for the deadline set by
`Observe`. Each operation has its own deadline. A row or text failure includes
the observed screen. Match visible output after each input to synchronize the test.

| Routine | Behavior |
| --- | --- |
| `ExpectText` | Find a substring in any visible row. |
| `ExpectLine` | Match one zero-based row. Trailing ASCII spaces are omitted. |
| `ExpectCell` | Match a cell's grapheme and attributes, including indexed or RGB colors. |
| `ExpectExit` | Require natural exit with the given code and read the remaining output. |

Use `Line`, `CellAt`, `Cursor`, `CursorVisible`, and `AlternateScreen` to
inspect output already read by the test. A wide grapheme occupies two cells.
Its second cell has empty text.

When wrapping is on, the cursor stays in the last column until the next
character wraps. A line feed moves down once and cancels the pending wrap.
If a variation selector makes the last grapheme too wide for the row,
the model moves the whole grapheme to the next row.

The screen model reads UTF-8 and terminal control sequences for cursor
position, erasing, scrolling at the bottom, wrapping, and the alternate screen.
The erase character sequence (`CSI n X`) clears up to `n` cells from the cursor to the end of the row.
It leaves the cursor in place.
The model tracks the standard semicolon-delimited SGR colors, bold, underline, and
inverse. Palette entries retain their indices. The model uses the
[cell-width policy](../../std/ui/tui.md#cell-width) of the standard TUI.

For widget and model tests, use
[`Std.Ui.Tui.Headless`](../../std/ui/tui/host.md#headless-sessions) to send events
directly to an MVU session and inspect its model and frame.

<!-- repository-only -->
## Sources

- [Public test API](../../../../src/fpas/std/test/terminal.fpas)
- [Terminal input encoding](../../../../src/fpas/std/test/terminal/input.fpas)
- [Output decoder](../../../../src/fpas/std/test/terminal/ansi.fpas)
- [Screen model](../../../../src/fpas/std/test/terminal/screen.fpas)
- [Decoder test](../../../../tests/native/process/screenmodel.fpas) and [input sequences](../../../../tests/native/process/screen_boundaries.fpas)
- [Cell styles](../../../../src/fpas/std/test/terminal/style.fpas)
- [Console and TUI tests](../../../../tests/native/process/terminalexamples.fpas)
- [Installed guide test](../../../../tests/native/toolchain/installedsdk.fpas)
<!-- /repository-only -->
