# Test a desktop view

Test business rules with direct calls to the update function. Use `Std.Test.Gui` to check what a desktop control sends.
The example below clicks a button in a CUI context. It opens no window and needs no sleep.

## Run a button test

Create an empty directory. Put the installed SDK on `PATH`.
On Linux, add the directory containing `libcui.so` to `LD_LIBRARY_PATH`.
On Windows, keep `cui.dll` beside `fpas.exe`.
Use the CUI library from that SDK for both the view and the test.

Save `buttons.fpasproj` and `buttons.fpas` together.

```json
{
  "version": 1,
  "name": "button-tests",
  "kind": "tests",
  "namespaces": ["Buttons"]
}
```

Save the following unit as `buttons.fpas`.

```pascal test
unit Buttons;

uses Std.Test as Test;
uses Std.Test.Assert as Assert;
uses Std.Test.Gui as Gui;
uses Std.Ui.Gui.Views as Views;

type Shot = Gui.Snapshot of string;

function Click(var Host: Gui.Driver): array of Shot;
begin
  const Tree: Views.View of string := Views.View.Button('save', 'Save', 'saved', true);
  const Initial: Shot := Gui.Step(var Host, Tree, [], 0.016);
  const Area: Gui.Bounds := Gui.Find(Initial, 'save').Unwrap().Area;
  const Point: Gui.Input := Gui.Input.MoveTo(Area.X + Area.Width / 2.0, Area.Y + Area.Height / 2.0);
  const Hover: Shot := Gui.Step(var Host, Tree, [Point], 0.016);
  const Press: Shot := Gui.Step(var Host, Tree, [Gui.Input.Button(0, true)], 0.016);
  const Released: Shot := Gui.Step(var Host, Tree, [Gui.Input.Button(0, false)], 0.016);
  return [Initial, Hover, Press, Released];
end function;

@Test.Fact
procedure SaveSendsOneMessage();
begin
  const Trace: array of Shot := Gui.Run(480.0, 320.0, Click);
  Assert.Equal(['Save'], Gui.Find(Trace[0], 'save').Unwrap().Texts);
  Assert.Empty(Trace[0].Messages);
  Assert.Empty(Trace[1].Messages);
  Assert.Empty(Trace[2].Messages);
  Assert.Equal(['saved'], Trace[3].Messages);
end procedure;

end unit;

```

```sh
fpas test buttons.fpasproj
```

Expect `PASS Buttons.SaveSendsOneMessage`. If the rectangle has zero width, check the control ID and the viewport first.

## Inspect a frame

Send `Input.ScrollPhase` before the scroll deltas. Use 0 for a wheel, 1 for fingers, 2 for momentum and 3 for cancellation.
`Input.Pinch` sends a zoom factor at the pointer. A factor of 1.1 zooms in by 10 percent.
`Input.Selection`, `Input.Replace` and `Input.ReplaceSelection` address the focused field in Unicode code points.
Send at most one selection and one replacement per frame. Use `ReplaceSelection` to set the resulting selection in the same edit.

`Run` creates a fresh context at scale one with reduced motion. Return observations from the callback.
Make assertions after `Run` releases editor buffers and destroys the context. Never keep a copy of the driver.
Return a failed lookup as a result when the test must report an error.

`Step` takes the current view, an ordered array of inputs and the frame duration in seconds.
Use logical coordinates. A drag uses a press, one or more moves, then a release in separate frames.
Use `Scroll` in lines, `Keyboard` with CUI key and modifier codes, and `EnterText` for text.
Use `WindowFocus` for activation and `Resize` for viewport changes.
To exercise primary shortcuts, call `StepWithShortcuts` with the same arguments and the current
subscription's `Shortcuts` array last. It uses the window host's key handling before drawing.
An active editor keeps its shortcuts. Use uppercase ASCII letters for shortcut keys.
The driver does not run other subscriptions or send operating system events.

Check `Failure` before using a snapshot. Apply `Messages` in order and rebuild the view for the next frame.
`Mismatch` compares the entire batch for equatable messages. It reports a frame number and counts.
Use `Assert.Equal` to see the differing payloads.
Read `NeedsRedraw` and `NextWakeup` before advancing time. A negative wakeup means no deadline.

`Find` uses the scoped ID, such as `left/save`. It requires one enabled submission inside the viewport.
`WaitFor` repeats the same view until a target is usable or the frame or simulated time limit expires.
An unexpected message stops the wait. Resolve the target again after any layout change.
Read `Area` for the full layout rectangle and `Visible` for the clipped rectangle.
A fully clipped target fails lookup. Use a point inside `Visible` for a partially clipped control.
An overlapping window or popup can still intercept input. Always check the resulting message or state.

| Task | Input or evidence |
| --- | --- |
| Focus a named editor | Send `Gui.Input.Focus('name', -1)` after the first layout. Check `Focused` before sending keys. |
| Focus the second half of a split button | Send `Gui.Input.Focus('save', 1)`. Check `Parts[1].Focused`. |
| Click a child | Resolve `Parts` again. Choose a positive hit rectangle by index or caption. Move, press and release in separate frames. |
| Scroll a named area | Send `Gui.Input.ScrollTo('list', 60.0)`. Read `ScrollY` after layout. Use `Scroll` for wheel routing. |
| Check a popup | Filter `Overlays` by `Gui.Layer.Popup`. Check the optional `Anchor`, `Area`, `Texts` and `Parts`. |
| Check a tooltip or toast | Filter by `Gui.Layer.Tooltip` or `Gui.Layer.Toast`. Advance the simulated clock with an empty input batch. |
| Drop two files | Send `Gui.Input.FileHoverAt(true, X, Y)`. Then send `FileHoverAt(false, X, Y)` and `DropFiles(['a.pdf', 'b.png'], X, Y)`. |

The driver resolves focus and scroll requests against the preceding successful layout.
Missing, ambiguous or invalid targets set `Failure`. Focus needs a visible, enabled, focusable target.
`Parts` lists interactive descendants in submission order. A part can move or disappear on the next frame.
`HasFocus` can also refer to an unnamed control.
Scroll offsets use logical points. CUI can clamp the request to the available content.

For unnamed widgets, filter `Controls` by `Role` and inspect their bounds in submission order.
For example, a `skeleton` has no hit target. A `progress-ring` exposes its painted `Fraction` and caption.
Determinate progress tracks also expose `Fraction`. Read `Icon` on a control or part to check a glyph,
such as the password visibility action. The color picker's two drag regions have the roles
`saturation-value` and `hue`. A reader's `anchor` gives its layout position even when it cannot take focus.

`Labels` contains clipped layout text and its bounds. `Texts` groups captions under controls, parts and surfaces.
`Value` copies a plain editor buffer. Passwords and one-time codes stay out of these observations.
Application messages and ordinary text can contain private data. Do not log them.
`Selection` reports submitted flags for styled buttons, toggles, swatches and multi-selects.
A contents outline uses the scroll ID followed by `/contents` and marks its active item.
A change message can precede the next presentation.

`Floating` includes other floating roots such as tour cards. `Closing` identifies dismissed popups and toast cards still in layout.
A tooltip can remain in layout during its fade. The snapshot does not measure opacity.
Use `Gui.Geometry(Driver)` after a step to compare vertex and index data in the same session.
Keep the viewport, time and other inputs fixed and include a change that must affect the result.
This hash cannot verify textures, clipping or final pixels. Use image comparisons for those.
File input uses CUI's limit of 64 nonempty paths per frame. A path cannot contain NUL.
The driver injects path names. The receiving widget can open the file, so use test fixtures for image uploads.

Use the SDK build of CUI. The [inspection adapter](../../../../../src/bootstrap/gui/inspection.c) reads the completed layout.
The [snapshot copier](../../../../../src/fpas/std/test/gui/inspection.fpas) copies evidence before the next frame.
Neither driver exposes CUI pointers in the snapshot.

[Driver source](../../../../../src/fpas/std/test/gui.fpas) · [Headless tests](../../../../../tests/native/gui/driverchecks.fpas)

## Frame ownership

Use the lower-level `Session` API if the test already owns a CUI context.
Create one state with `Session.Open()` per context. Keep it on the owner thread and do not copy it.
Between frame begin and end, call `Session.Paint(var State, Context, Tree, Number)` with a positive frame number.
Apply the returned messages after drawing. A render error fails the test.
Call `Session.Close(var State)` before destroying the context.
For the exact signature, run `fpas doc Std.Test.Gui.Session.Paint`.
See [the GUI host](host.md) for a desktop application.

## Isolated regressions

<!-- repository-only -->
The [native harness](../../../../../tests/native/gui/host.fpas) runs the positive controls without a window.
The separate [diagnostic project](../../../../../tests/native/gui/diagnostics.fpasproj) runs the same controls and strict regression checks.
See the [scenarios](../../../../../tests/native/gui/pilots.fpas) and [test cases](../../../../../tests/native/gui/diagnostics.fpas).
<!-- /repository-only -->

- `ReducedMotion(false)` enables animations until the next change. Use 30 frames at 60 Hz to settle a popup.
- `ClearFocus` clears the current and pending focus before layout. It does not simulate window deactivation.
- `DisableFrame` places the submitted tree in a disabled scope for this frame only.
- `WakeAfter(seconds)` requests a wakeup for this frame. The earliest request wins.
  Supply the remaining time on each frame to model an independent deadline.
- `HoverCards` lists the scoped IDs of card bodies built in the frame. A closing animation can still submit content.
- `Find` can locate the composer box. Use its bounds to target the model button. The button has no public child ID.

<!-- repository-only -->
Run these commands from the source root. On Linux, select an isolated directory containing only the candidate `libcui.so`.
Build each candidate with the same SDK inspection adapter. An upstream-only library lacks `fpas_cui_observe`.
Check its hash and the dynamic loader trace. Keep the installed SDK unchanged.

```sh
sha256sum "$CUI_DIR/libcui.so"
LD_LIBRARY_PATH="$CUI_DIR" bin/fpas test --jobs 1 tests/native/gui/diagnostics.fpasproj
LD_LIBRARY_PATH="$CUI_DIR" bin/fpas test --no-build --jobs 1 --filter Menu043 tests/native/gui/diagnostics.fpasproj
```

Change `CUI_DIR` between runs. Reuse the same test binary with `--no-build`.
Use `Search042`, `Menu043`, `Hover051` and `Control` to select groups.
Run `RestoreTriggerAfterEscape` separately to distinguish focus restoration from deferred search focus.
A failing diagnostic returns a nonzero exit code. Check the assertion and the positive controls.
A build error, missing library or timeout cannot demonstrate a widget regression.
<!-- /repository-only -->

## Step through a window

Use [Std.Test.Gui.RunWindow](../../../../../src/fpas/std/test/gui.fpas) to repeat the same exercise in a visible `Std.Ui.Window`.
It selects the renderer through `Std.Ui.Gui.Host.Desktop`.
For reproducible tests, `Automatic` uses the CUI software renderer in this driver.
Set [Renderer](renderers.md) to `Vulkan` to require Vulkan presentation.
The driver fails the test if the requested renderer is unavailable.
Run it on the main thread. Pass the application's `Std.Ui.Gui.Options` and the callback that you use with `Run`.
The driver uses the window settings and content padding. It does not start the application's worker pool.
For the same root layout as `Run`, set `ContentPadding := None`.

Each `Step` queues input in the router before the frame starts. It returns a copied `Snapshot`.
Inspect the messages, apply the update function and pass the new view to the next step.
The driver presents each frame through `Std.Ui.Gui.Host.Desktop`.
The window uses its own clock. Use display-free `Run` for tests that require exact elapsed times.

Use whole logical points for a window resize. Check the measured width and height in subsequent snapshots.
Limit the number of frames. A window manager can constrain the requested size.
`Scale` gives device pixels per point. `WindowFocused` reports window activation. `HasFocus` reports control focus.
The driver releases the window when the callback returns.

On Windows the test uses the current desktop. On Linux use a display that supports X11 or Wayland.
For X11, you can start the program under Xvfb.
Keep unrelated input away from the test window. The driver does not move the system pointer.
Use the separate OS tests for keyboard focus changes and close requests.

## OS window tests

Use [Std.Test.Gui.Window](../../../../../src/fpas/std/test/gui/window.fpas) to check OS input and the real desktop loop.
Keep this executable separate from display-free tests. Start with a deterministic test of the same view in `Std.Test.Gui`.

<!-- repository-only -->
Use the [subscription test](../../../../../tests/native/gui/window.fpas) as a complete example.
It opens a software window in fullscreen mode and checks the display callback against the active backend.
It reads the initial state, restores the window, enters fullscreen again and restores it before changing the thread count.
Win32 must report fullscreen. A bare Xvfb display has no window manager to apply the request.
Run it from the repository root. Start the executable without arguments.
The test checks focus before the first click and again after resizing the window.
These OS tests run separately from the [full test suite](../../../program-structure/build/bootstrap.md#verify-a-change).
<!-- /repository-only -->

### Windows

Use the Win32 backend. Call `Window.Check` on the main thread before you create any windows on that thread.
The controller creates a [private desktop](../../../../../src/fpas/std/test/gui/desktop.fpas) for each scenario.
The child joins that desktop before it opens a window. The user's desktop stays visible.

<!-- repository-only -->
```powershell
.\bin\fpas.exe build .\tests\native\gui\window.fpas .\bin\sdk-window-test.exe
.\bin\sdk-window-test.exe
```
<!-- /repository-only -->

The [platform adapter](../../../../../src/fpas/std/test/gui/platform.fpas) verifies the window title, process ID and keyboard focus before it posts input.
The child clears or restores keyboard focus on its window thread when it reads a focus action.
The controller waits for the application to report the new focus state.
The test leaves the system pointer in place. If Windows denies desktop access, the test reports a blocked run.

### Linux

Install Xvfb, X11 and XTest. Make `Xvfb` and the installed SDK available on `PATH`.

<!-- repository-only -->
```sh
fpas build tests/native/gui/window.fpas ./window-test
./window-test
```
<!-- /repository-only -->

The controller starts a private X11 server with TCP disabled. It obtains the new display number from the server.
It uses XTest for pointer and keyboard events. It sends a window manager close request to the selected window.
The controller stops on unexpected focus loss. A missing test facility blocks the run.

### Write a scenario

1. Call `Window.Check` once from a separate test program. Give each scenario a unique name, size and ordered steps.
2. In the child callback, run the usual application with `Gui.RunWithSubscriptions`.
   Use the launch title and requested dimensions. Keep the normal model and update function.
3. Set [OnLayout](subscriptions.md#observe-a-layout) in the subscription selector.
   Call `Window.Report` with the launch data, completed frame and a short ASCII state label.
   Reserve stdout and stdin for the controller. Send diagnostics to stderr.
4. Set each step's `Expect` to the state that permits its action.
   A click needs a unique enabled target inside the viewport. The controller scales its center to client pixels. Set `Fraction` to change the horizontal click position.
   The other actions are `Escape`, `TypeX`, `Tab`, `Resize(Width, Height)`, `Blur`, `Restore` and `Close`.
   Give the new client size in points. End with `Close`. The process must exit with zero and leave stderr empty.
   Use `DuringMotion` only for a stable target during a continuous animation, such as a progress indicator.

The first frame identifies the run, process, backend, renderer, viewport and scale.
The test requires the software renderer. Each action has a sequence number.
The next real frame acknowledges it. The controller then waits for the expected state and focus.
A report is limited to 2048 bytes. The parent bounds pending output and allows only one outstanding action.

Startup has 15 seconds. Each action and shutdown have separate five-second deadlines.
Check the expected state after each action. An extra frame alone cannot identify what woke a window.
<!-- repository-only -->
The SDK test checks the diagnostic from a deliberately failing child, then exercises direct input and OS events.
Expect `PASS window failure diagnostics` and `PASS subscriptions`.
<!-- /repository-only -->
