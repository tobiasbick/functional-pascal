# First terminal application

Put the native SDK on PATH. For a starter project, run `fpas init tui Inbox` and `fpas run Inbox/Inbox.fpasproj`.
For a single file, save the program below as `terminal.fpas`.
Run `fpas run terminal.fpas` in an interactive terminal.

```pascal
program FirstTerminal;

uses Std.Console as Console;
uses Std.Ui.Mvu as Mvu;
uses Std.Ui.Tui.Headless as Headless;
uses Std.Ui.Tui.Host as Host;
uses Std.Ui.Tui.Views as Views;

type View = Views.View of boolean;

type Transition = Mvu.Transition of (boolean, boolean, boolean);

type Options = Headless.Options of (boolean, boolean);

function Update(Model: boolean; Message: boolean): Transition;
begin
  return Transition(Model := Message);
end function;

function Screen(Enabled: boolean; Size: Console.Dimensions): View;
begin
  const Caption: string := if Enabled then
    'Disable notifications'
  else
    'Enable notifications'
  end if;
  return View.Button('mail', Caption, not Enabled, true);
end function;

begin
  discard Host.Run(false, Update, Screen, Options(CloseOnQ := true)).Unwrap();
end;

end program;

```

The host focuses the first enabled button. Press Enter or Space to change the caption to **Disable notifications**.
The button sends the proposed boolean. Update stores it and the next frame keeps focus on `mail`.
Press `q` or Escape to exit. The example changes only its own model.

The view receives the terminal dimensions on each render. Use `Size.Columns` to choose a shorter caption in a narrow terminal.
The [host](host.md) returns a result after restoring the terminal. Handle that result to report startup or rendering errors.

## Layout and input

Use stable, unique control IDs. Use Tab and Shift+Tab to move focus between enabled controls.
Press Enter or Space to activate the focused button. Pointer input uses the rendered control rectangles.
When the terminal resizes, compute the layout from the new `Size` and retain the selection in the model.

| Task | View or next command |
| --- | --- |
| Place controls in a row or column | Supply a child array and `Views.Flow(Gap := 1)` to `View.Row` or `View.Column`. Switch to a column for a narrow screen. |
| Add padding or constrain the width | Read `fpas doc Std.Ui.Tui.Views.View.Box` and `fpas doc Std.Ui.Tui.Views.BoxOptions`. |
| Fit a label into a fixed number of cells | Measure with `Std.Ui.Tui.Width` and clip with `Std.Ui.Tui.Clip`. String length can differ from cell width. |
| Add a field or status bar | Read `fpas doc Std.Ui.Tui.Editor.Field` or `fpas doc Std.Ui.Tui.Views.WithStatus`. |
| Inspect available controls | Run `fpas doc --search Button --scope Std.Ui.Tui`. |

Use `fpas doc mvu` for background work and subscriptions. Keep input handling responsive during a slow operation.
Use `fpas doc gui` to build a desktop version of the same model.

## Test focus and input

Test a view without a terminal using `Std.Ui.Tui.Headless`. Save these two files in an empty directory.
The first file is `focus.fpasproj`.

```json
{
  "version": 1,
  "name": "focus-tests",
  "kind": "tests",
  "namespaces": ["Focus"]
}
```

Save this unit as `focus.fpas`.

```pascal test
unit Focus;

uses Std.Console as Console;
uses Std.Test as Test;
uses Std.Test.Assert as Assert;
uses Std.Ui.Mvu as Mvu;
uses Std.Ui.Tui.Headless as Headless;
uses Std.Ui.Tui.Views as Views;

type View = Views.View of boolean;

type Transition = Mvu.Transition of (boolean, boolean, boolean);

type Session = Headless.Session of (boolean, boolean, boolean);

type Options = Headless.Options of (boolean, boolean);

function Update(Model: boolean; Message: boolean): Transition;
begin
  return Transition(Model := Message);
end function;

function Screen(Enabled: boolean; Size: Console.Dimensions): View;
begin
  return View.Button('mail', 'Notifications', not Enabled, true);
end function;

@Test.Fact
procedure EnterChangesTheModel();
begin
  var State: Session := Headless.Start(
    false, Update, Screen, Console.Dimensions(Columns := 24, Rows := 3), Options()
  ).Unwrap();
  Assert.Equal(Some('mail'), Headless.Snapshot(State).FocusId);
  Assert.IsFalse(Headless.Snapshot(State).Model);

  const Key: Console.Event := Console.Event.KeyPressed(
    Console.Key.Enter, Console.Modifiers(Shift := false, Alt := false, Ctrl := false)
  );
  Assert.Equal(Mvu.Admission.Accepted, Headless.Send(var State, Key));
  discard Headless.Step(var State).Unwrap();

  Assert.IsTrue(Headless.Snapshot(State).Model);
  Assert.Equal(Some('mail'), Headless.Snapshot(State).FocusId);
  Headless.Close(var State);
end procedure;

end unit;

```

Run `fpas test focus.fpasproj`. Expect `PASS Focus.EnterChangesTheModel`.
To inspect layout, pass the snapshot's `Picture` to `Std.Ui.Tui.Frames.Controls`.
To check startup, terminal rendering, or exit in a separate process, run `fpas doc terminal-testing`.

<!-- repository-only -->
[Terminal handbook](README.md) · [Same choice in a window](../gui/first-app.md) · [Button](widgets/button.md)
<!-- /repository-only -->
