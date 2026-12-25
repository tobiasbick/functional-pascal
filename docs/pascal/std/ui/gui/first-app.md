# First desktop window

Install the native SDK and put its binary directory on `PATH`.
Keep `cui.dll` on Windows or `libcui.so` on Linux beside the compiler.
[`fpas run`](../../../program-structure/cli/cli.md#running-a-program) adds that directory to the program's library search path.
The default Linux SDK uses X11. A [custom SDK](../../../program-structure/build/cui-build.md) can use a different backend.
Use `Gui.Options.Renderer` to [choose how the window draws](renderers.md).
For example, set `Renderer := Gui.Renderer.OpenGl` to require OpenGL.
Check `Gui.HasRenderer` for SDK support and handle `Gui.RunError.RendererUnavailable` if the driver cannot provide it.
Use [OpenGL fragment shaders](opengl.md) to create images from GLSL functions.

For a starter project, run `fpas init gui Preferences` and `fpas run Preferences/Preferences.fpasproj`.
For a single file, use the example below.

Save the program as `window.fpas`. Run `fpas run window.fpas`.
The program must call `Gui.Run` on the main OS thread.

```pascal
program FirstWindow;

uses Std.Ui.Gui as Gui;
uses Std.Ui.Gui.Views as Views;
uses Std.Ui.Mvu as Mvu;

type View = Views.View of boolean;

type Transition = Mvu.Transition of (boolean, boolean, boolean);

function Update(Model: boolean; Message: boolean): Transition;
begin
  return Transition(Model := Message);
end function;

function Screen(Enabled: boolean): View;
begin
  const Caption: string := if Enabled then
    'Disable notifications'
  else
    'Enable notifications'
  end if;
  return View.Button('mail', Caption, not Enabled, true);
end function;

procedure Notify(Model: boolean; Request: Mvu.HostRequest of boolean);
begin
end procedure;

begin
  discard Gui.Run(
    false, Update, Screen, Notify, Gui.Options(Title := 'Preferences', Width := 360, Height := 180)
  ).Unwrap();
end;

end program;

```

Select **Enable notifications**. The button sends `true`. Update commits the new state and the caption changes to **Disable notifications**.
Click again to reverse the choice. Close the window to end the session.
The example keeps the choice in memory. It sends no notifications.

The first two Transition types describe the model and message. The third is the type of custom host requests.
This example sends none. For a recoverable startup error, handle the [host result](host.md) before calling Unwrap.

## Layout and input

Give each interactive control a unique, stable ID. A caption can change while the ID stays the same.
Keep the current value in the model. Rebuild the view from that value after each update.
The host processes input and draws the next frame. Leave the event loop to `Gui.Run`.

| Task | View or next command |
| --- | --- |
| Stack a heading and a button | In `Screen`, return `View.Column([View.Text('Mail'), View.Button('mail', Caption, not Enabled, true)])`. |
| Arrange actions side by side | Pass the children to `View.Row`. Keep IDs unique across the window. |
| Change a setting | Read `fpas doc Std.Ui.Gui.Views.View.Checkbox`. The callback turns the proposed boolean into a message. |
| Edit and validate text | Read `fpas doc Std.Ui.Gui.Views.View.TextInput`. Store the proposed text in the model and derive the enabled state of the Save button from validation. |
| Fit content into a small window | Read `fpas doc Std.Ui.Gui.Views.View.ScrollArea`. Check the smallest supported window size. |
| Inspect the available options | Run `fpas doc Std.Ui.Gui.Options` or `fpas doc --search Button --scope Std.Ui.Gui`. |

Use `fpas doc mvu` for background work, subscriptions, and host requests.
For example, return a command from `Update` to load a file. Apply its reply as another message.
Avoid blocking the UI thread while waiting for the result.

## Check the interaction

Call `Update(false, true)` in a unit test and check that its model is `true`.
To check the actual button, use `fpas doc gui-testing`. It shows a complete test with pointer input and no visible window.
If the button sends no message, check its enabled state, ID, and rectangle in that order.
For the terminal version, run `fpas doc tui`.

<!-- repository-only -->
[Desktop handbook](README.md) · [Desktop tests](testing.md) · [Same choice in a terminal](../tui/first-app.md) · [Button](widgets/button.md)
<!-- /repository-only -->
