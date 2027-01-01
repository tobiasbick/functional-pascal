# `Std.Console`

Standard text output and interactive terminal sessions. Import as
`uses Std.Console as Console;`. Use [Std.Io.Streams](io/streams.md) for byte I/O.

## Routines

- `procedure Write of T(Text: T); where T: Printable;` — writes `Text` to standard output without a
  trailing newline.
- `procedure WriteLn of T(Text: T); where T: Printable;` — writes `Text` followed by a newline to
  standard output.
- `procedure WriteError of T(Text: T); where T: Printable;` — writes `Text` to standard error
  without a trailing newline.
- `procedure WriteErrorLn of T(Text: T); where T: Printable;` — writes `Text` followed by a newline
  to standard error.

## Rules

- Each routine accepts one [`Printable` value](../language/types/generics.md#type-constraints).
  To combine values, use [string interpolation](../language/basics/interpolation.md) as in `Console.WriteLn($'{Name}: {Count}')`.
  A field without a format code uses the same representation as direct console output.
- The console writes strings and characters directly. Records show field names and values.
  Arrays use brackets. Enum values show the variant and any payload.
  Nested strings use double quotes. LF and CRLF start a new line with four spaces.
  Other control characters stay escaped. Nested characters use their scalar number.
- Use this representation for inspection. Values nested 24 levels deep show
  `...`. Use explicit formatting for stable output or to omit private fields.
- Text output writes UTF-8 to redirected streams and Linux terminals. On an
  attached Windows console, text output writes Unicode through the console.
- Console operations are external I/O. Use them outside `parallel` initializers
  and contract clauses.

## Interactive terminal

`OpenTerminal()` returns an owned `Terminal` or an `IoError`. Bind the session
with `using const`. The session enables the alternate screen, mouse reports,
and immediate input. It disables automatic line wrap (`ESC[?7l`) and hides
the cursor (`ESC[?25l`). Release leaves the alternate screen, shows the cursor,
enables automatic line wrap, and restores the original OS terminal modes.

Standard input and standard output must be attached to a terminal.
`OpenTerminal()` returns `IoError.TerminalInputRequired`,
`IoError.TerminalOutputRequired`, or `IoError.TerminalInputAndOutputRequired`
for missing attachments. A second session returns `IoError.Busy`.
Use an interactive SSH connection with a pseudoterminal for remote sessions.

| Routine | Result |
| --- | --- |
| `Size(Session)` | The visible columns and rows, or an I/O error |
| `MoveTo(Session, Column, Row)` | Move the cursor. A position outside the visible terminal returns `IoError.Limit`. |
| `ReadEvent(Session, TimeoutMs)` | An event, `None` on timeout, or an I/O error. Zero polls for ready input. |

### Render while waiting for input

Call `Console.ShareOutput(Session)` to get a borrowed `Console.TerminalOutput`.
Pass this view to one [rendering task](execution/tasks.md). Keep `ReadEvent` in the task that owns the session.
The renderer can call `Output.Size()` and `Output.MoveTo(Column, Row)` while the owner waits for input.
Use `Console.Write` to draw. Serialize cursor moves and text in one renderer because other writes can interleave.

On Linux and Windows, a positive input timeout in a task uses one I/O worker.
A zero timeout polls immediately. Outside a task, the caller waits on its own thread.
A slow output device can still block a write. The view does not own the terminal or extend its lifetime.
Join the renderer before releasing the session. A stale view returns `IoError.WrongType`.
Cancellation and scope exit restore the saved modes when the owner releases the terminal.

### Position and width

Coordinates use cells and start at zero at the top left. Writing into the
last column leaves the cursor on that row. For full-width frames, position
each row with `MoveTo(Session, 0, Row)` and draw at most the reported column
count in cells. Explicit line breaks still work. `WriteLn` appends one.

Use `Write` for text, colors, and escape sequences. Write `ESC` as `#27` in
FPAS. The terminal emulator determines the available colors and the display
width of glyphs.

Use [Std.Ui.Tui](ui/tui.md) to draw styled rows and clip by display cells.
`Strings.Slice` counts Unicode scalars.

## Terminal events

Match all eight `Console.Event` variants in an exhaustive `case`. Use `_` to
ignore payload fields when you only need the variant.

| Variant | Payload | Meaning |
| --- | --- | --- |
| `KeyPressed` | `Code: Key; Held: Modifiers` | Nonprinting key such as `Key.Left` or `Key.Escape` |
| `TextEntered` | `InputText: string; Held: Modifiers` | One Unicode scalar or control chord |
| `MouseDown` | `Button: Button; At: Cell; Held: Modifiers` | Button pressed at a cell |
| `MouseUp` | `Button: Button; At: Cell; Held: Modifiers` | Button released at a cell |
| `MouseMoved` | `At: Cell; Held: Modifiers` | Pointer moved to a cell |
| `MouseWheel` | `Delta: int64; At: Cell; Held: Modifiers` | Vertical wheel movement at a cell |
| `Resized` | `Size: Dimensions` | New visible dimensions |
| `InputClosed` | — | End of input |

For example, use `when Console.Event.TextEntered(InputText := const Key: string, Held := _):`
to bind the input text to `Key`. Choose a local name distinct from all visible
names, including unit aliases. [Binding names](../language/basics/variables.md#lexical-scopes-and-shadowing)

`Held` reports Shift, Alt, and Control when available. Control+C arrives as
`TextEntered` with `InputText = 'c'` and `Held.Ctrl = true`. Escape can take a short
interval to distinguish it from the start of a terminal sequence. A positive
wheel delta scrolls up. A typical notch reports 120. On `Resized`, update your
bounds and redraw the visible area.

## Terminal examples

Build the examples from the repository root. Start them in an interactive
terminal.

| Example | What it shows |
| --- | --- |
| [Screen](../../../examples/std/console/screen.fpas) | Clear the screen and draw colored rows with wide and combining characters. The demo exits on input or after three seconds. |
| [Concurrent renderer](../../../examples/std/console/renderer.fpas) | One task reads events while another draws the status line. Click or resize the terminal. Press `q` to quit. |
| [Keyboard](../../../examples/std/console/keyboard.fpas) | Move a marker with the left and right arrow keys. Escape, `q`, or Control+C quits. |
| [Mouse](../../../examples/std/console/mouse.fpas) | Left-click to display cell coordinates. Scroll to display the signed wheel delta. Escape, `q`, or Control+C quits. |
| [Layout and buttons](ui/tui/frames.md#terminal-example) | Reflow a view after resize and route keyboard and mouse input to MVU. |

```sh
bin/fpas build examples/std/console/screen.fpas ./terminal-screen
./terminal-screen
bin/fpas build examples/std/console/keyboard.fpas ./terminal-keyboard
./terminal-keyboard
bin/fpas build examples/std/console/renderer.fpas ./terminal-renderer
./terminal-renderer
bin/fpas build examples/std/console/mouse.fpas ./terminal-mouse
./terminal-mouse
```

On Windows, run `.\bin\fpas.exe build examples\std\console\screen.fpas .\terminal-screen.exe`
and start `.\terminal-screen.exe`. Replace `screen` with `keyboard`, `renderer` or `mouse`
in the source and executable names to run the other examples.

The [example tests](../../../tests/native/process/terminalexamples.fpas)
use [`Std.Test.Terminal`](../program-structure/cli/terminal-testing.md) to send input
and check the screen. See the [MVU terminal timer](ui/mvu.md#terminal-timer)
for an event loop that runs input and timed work in concurrent tasks.

## Example

```pascal run
program ConsoleDemo;

uses Std.Console as Console;

procedure Show of T(Value: T);
where T: Printable;
begin
  Console.WriteLn(Value);
end procedure;

begin
  Console.Write('Hello, ');
  Console.WriteLn('FPAS');
  Show(42);
  Show([1, 2, 3]);
end;

end program;

```

```text stdout
Hello, FPAS
42
[1, 2, 3]
```

[Source](../../../src/fpas/std/console.fpas) ·
[Printable tests](../../../tests/fpas/compiler/conformance/language/generics.fpas) ·
[Redirected console test](../../../tests/native/process/streams.fpas) ·
[Interactive console tests](../../../tests/native/process/terminal.fpas)
