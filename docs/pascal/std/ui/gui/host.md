# `Std.Ui.Gui`

`Gui.Run` opens a CUI desktop window and presents views from an
[MVU session](../mvu.md). Call it on the main OS thread before starting a task
scope. Use [`Std.Ui.Gui.Views`](views.md) to describe the view and give each
child slice a distinct scope. The host keeps [profile photos](capture.md),
[images and timer start times](disclosure.md) by scope and ID for the lifetime of the window.

Use `Gui.RunWithSubscriptions` to select
[window events, timers, and background sources](subscriptions.md) from the model.

- `Initial` is the first model. `Update` receives GUI messages and job replies.
- `Describe` builds an immutable view from each committed model.
- `Notify` observes host requests after the model changes.
- `Options` sets the title, initial size, [renderer](renderers.md), mailbox capacity and active job limit.
  `MinWidth` and `MinHeight` set the window's minimum size in logical points.
  `ContentPadding` sets the view inset. Use `None` to draw directly in the CUI root.
  On Windows, enable `CustomTitleBar` only with a [TitleBar](widgets/titlebar.md) at the top of the view.
  Other platforms keep the system frame.
- Set `LoadSystemCjk := true` to load a system font for Chinese, Japanese and Korean text.
  CUI calls `cui_font_add_system_fallback` once at startup. If no font is available,
  the default fonts stay in use. The option defaults to false to avoid loading a 17–20 MB font.
- Set `Fullscreen := true` to open on the whole display. Use the [desktop commands](widgets/desktop.md#window-and-clipboard) to leave fullscreen.
- `SoftwareThreads := Some(4)` requests four drawing threads including the window thread.
  The software renderer limits the count to 1 through 32. With `None`, it uses up to eight cores.
  This setting does not affect GPU renderers or MVU workers.
- `OnNativeDisplay` receives the borrowed display connection once on the window thread before the event loop starts.
  Native X11 supplies a `Display *`. Native Wayland supplies a `wl_display *`. Other backends supply `None`.
  Use the pointer only during the callback. Do not close the connection or send it to a worker.

## Native window loop

The host collects widget messages while drawing and dispatches them after the view is complete.
On Windows and macOS, the system can keep control of the window loop during a resize.
The host registers a read-only callback with `cui_app_set_live_frame` on the window thread.
It redraws the committed view without dispatching messages or starting jobs.
[`View.Responsive`](navigation.md) reads the current viewport during that redraw.

With an [observer](subscriptions.md#observe-a-layout), the host ends layout immediately before the blocking presentation call.
The pinned CUI ignores a second `cui_end_frame` on a closed frame.
The normal window call still presents the frame and waits for input.
Check this behavior when updating CUI. Without an observer, CUI ends the frame during presentation.

The host runs deferred work in an independent task scope.
After the [MVU mailbox](../mvu/runner.md) accepts progress or a final reply, the worker calls `cui_app_wake`.
CUI combines wakeups before the next frame. The mailbox keeps the individual messages.
Only the window thread can schedule a timer with `cui_request_wakeup`.

With a [close subscription](subscriptions.md#confirm-a-close), the host enables `cui_app_set_intercept_close`.
The window stays open until the model requests closure.
`cui_app_close_requested` reports pending requests once. Disabling interception clears any pending request.

Use `Mvu.HostAction.Focus` with the scoped ID of an enabled button,
checkbox, switch, slider, or editor. Tab strips use CUI's keyboard navigation.
Hoverable cards with stable IDs also accept focus requests.
`Mvu.HostAction.Close` ends the session. The host cancels and joins its jobs
before it destroys the window. `Run` returns `Ok(true)` on normal closure.

Use the [desktop layout API](layout.md) to size and arrange the view.

The model supplies the committed text. The host keeps a writable UTF-8 buffer
for each visible editor, grows it when the committed value grows, and releases
it when the editor leaves the view. Text changes and single-line submissions
both call the editor's message handler.

## Run the example

The [desktop slices example](../../../../../examples/std/ui/gui/slices.fpas)
switches between Notes and Search. Click **Read file** in Notes to load a file
on a background task. The two slices retain their own models when swapped.

On Linux, run this command from the repository root.

```sh
bin/fpas run examples/std/ui/gui/slices.fpas -- docs/README.md
```

On Windows, invoke `bin/fpas.exe`. The [run command](../../../program-structure/cli/cli.md#running-a-program)
adds the SDK library directory to the child process's search path.

## Verification

The native GUI test draws into a CUI context without a window. It sends keys
and mouse input and checks scoped editing, submission, focus, live redraw,
disabled controls, and text buffer lifetime. It also checks
[window event delivery and modal dismissal](subscriptions.md#verification).
The same test checks responsive branches, keyboard navigation, and sheet dismissal.

The native test copies internal units under a test namespace. Keep public GUI units directly in
`src/fpas/std/ui/gui/` and group implementation units in its subdirectories.
The fixture preserves the directory structure and imports public units from the SDK.

Use [Std.Test.Gui](../../../../../src/fpas/std/test/gui.fpas) to compare a view with direct CUI drawing.
Create one state with `Session.Open()` per context. Between CUI frame begin and end, call
`Session.Paint(var State, Context, Tree, Number)` with a positive frame number.
Apply the returned messages after drawing. Call `Session.Close(var State)` before destroying the context.
The caller owns the CUI context and supplies its pointer. A render error fails the test.
Keep one mutable session per context. Do not copy it or share it between threads.
See the [headless test](../../../../../tests/native/gui/workflows.fpas) for a complete frame.

[Live resize](../../../../../src/fpas/std/ui/gui/host/live.fpas) ·
[Editor input](../../../../../src/fpas/std/ui/gui/inputs/buffers.fpas) ·
[Host source](../../../../../src/fpas/std/ui/gui.fpas) ·
[Widget renderer](../../../../../src/fpas/std/ui/gui/rendering/widgets.fpas) ·
[CUI bindings](../../../../../src/fpas/std/ui/gui/host/cui.fpas) ·
[Renderer](../../../../../src/fpas/std/ui/gui/rendering/frame.fpas) ·
[View dispatch](../../../../../src/fpas/std/ui/gui/rendering/dispatch.fpas) ·
[Editor buffers](../../../../../src/fpas/std/ui/gui/host/editors.fpas) ·
[Native test](../../../../../tests/native/gui/host.fpas) ·
[Headless driver](../../../../../tests/native/gui/renderer.fpas)
