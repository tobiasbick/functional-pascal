# `Std.Ui.Gui`

For `web-wasm32`, use [`Gui.Step` or `Gui.StepWithSubscriptions` with the browser host](../../../program-structure/compiler/web.md#drive-the-session).
The following desktop entry points use a native window.

`Gui.Run` opens a [`Std.Ui.Window`](../window.md) and presents CUI views from an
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
  Native Win32 supplies an `HWND`. Native X11 supplies an `xcb_connection_t *`. Native Wayland supplies a `wl_display *`.
  Use the pointer only during the callback. Do not close the connection or send it to a worker.

## Native window loop

`Gui.Run` and `Gui.RunWithSubscriptions` run on [`Std.Ui.Window`](../window.md) through `Std.Ui.Gui.Host.Desktop` and `Std.Ui.Gui.Host.Session`.
The host drives the window event loop, CUI core frame, input routing, and presentation using the core-only CUI library without `cui_app_*`.

The host collects widget messages while drawing and dispatches them after the frame ends.
On Windows and Wayland, the system can keep control during an interactive resize.
`Std.Ui.Window.SetLiveRedraw` registers a read-only callback on the window thread.
It redraws the committed view without dispatching messages or starting jobs.
[`View.Responsive`](navigation.md) reads the current viewport during that redraw.

Each frame ends with `cui_end_frame` before presentation.
If an [OnLayout observer](subscriptions.md#observe-a-layout) is set, the host invokes it with the completed snapshot before presenting.

The host runs deferred work in an independent task scope.
After the [MVU mailbox](../mvu/runner.md) accepts progress or a final reply, the worker wakes the owner with `Std.Ui.Window.Wake`.
The window wait combines wakeups before the next frame. The mailbox keeps the individual messages.
Only the window thread schedules timers with `cui_request_wakeup` and monotonic deadlines.

With a [close subscription](subscriptions.md#confirm-a-close), the host intercepts native `Window.Kind.Close` events.
The window stays open until the model returns `Mvu.HostAction.Close`.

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

## Shared CUI core and session engine

The host bindings include scroll phases, pinch regions, IME edits and the optional `SetEditDoc` callback.
`SystemButtonsRect` reserves space when a platform draws the window controls.
The host applies [pinch, scroll phase and edit events](../window/events.md) before layout.
It separates successive replacements across frames so each edit reaches CUI.
After each frame, it copies the focused document and selection to the window adapter.
For documents over 4000 UTF-8 bytes, it sends an empty context. Password text stays private.
See [Windows](../window/windows.md), [Wayland](../window/wayland.md) and [X11](../window/x11.md) for platform support.

The [session engine](../../../../../src/fpas/std/ui/gui/host/session.fpas) uses the [CUI core](../../../../../src/fpas/std/ui/gui/host/core.fpas) for each frame.
The [input router](../../../../../src/fpas/std/ui/gui/host/router.fpas) uses [key and window maps](../../../../../src/fpas/std/ui/gui/host/keymap.fpas) and the displayed hit regions.
The [platform bridge](../../../../../src/fpas/std/ui/gui/host/platform.fpas) records cursor, caret, clipboard and title-bar requests.

The [desktop host](../../../../../src/fpas/std/ui/gui/host/desktop.fpas) selects a [renderer](renderers.md) for the open window.
The [software presenter](../../../../../src/fpas/std/ui/gui/host/software.fpas) retains a BGRA buffer and updates damaged tiles.
The [Vulkan presenter](../../../../../src/fpas/std/ui/gui/host/vulkan.fpas) sends CUI draw data to `Std.Graphics.Vulkan.UiLayer`.
If presentation is deferred, it keeps a [copy of the draw list](../../graphics/vulkan/shaders.md#ui-pipeline-shaders) and holds its textures for the retry.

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

Use `Gui.SavePng(Tree, Settings, Count, Path)` to draw a fixed view without a window.
It renders Count frames at 60 Hz and scale one. It uses the software renderer and does not dispatch messages.
The function returns false for invalid dimensions or paths, a failed paint operation or a failed write.

The [test driver](../../../../../src/fpas/std/test/gui.fpas) binds software texture operations for images and drawing controls.
It releases the CUI context before destroying the renderer.

The native GUI test draws into a CUI context without a window. It sends keys
and mouse input and checks scoped editing, submission, focus, live redraw,
disabled controls, and text buffer lifetime. It also checks
[window event delivery and modal dismissal](subscriptions.md#verification).
The same test checks responsive branches, keyboard navigation, and sheet dismissal.

The native test copies internal units under a test namespace. Keep public GUI units directly in
`src/fpas/std/ui/gui/` and group implementation units in its subdirectories.
The fixture preserves the directory structure and imports public units from the SDK.

Use [Std.Test.Gui](../../../../../src/fpas/std/test/gui.fpas) to compare a view with direct CUI drawing.
It shares the host's input router. See [frame ownership](testing.md#frame-ownership) and the [headless test](../../../../../tests/native/gui/workflows.fpas).

[Editor input](../../../../../src/fpas/std/ui/gui/inputs/buffers.fpas) ·
[Host source](../../../../../src/fpas/std/ui/gui.fpas) ·
[Widget renderer](../../../../../src/fpas/std/ui/gui/rendering/widgets.fpas) ·
[CUI bindings](../../../../../src/fpas/std/ui/gui/host/cui.fpas) ·
[Renderer](../../../../../src/fpas/std/ui/gui/rendering/frame.fpas) ·
[View dispatch](../../../../../src/fpas/std/ui/gui/rendering/dispatch.fpas) ·
[Editor buffers](../../../../../src/fpas/std/ui/gui/host/editors.fpas) ·
[Native test](../../../../../tests/native/gui/host.fpas) ·
[Contract test](../../../../../tests/native/gui/host/contract.fpas) ·
[Contract probe](../../../../../tests/native/gui/contract/main.fpas) ·
[Contract CUI](../../../../../tests/native/gui/contract/cui.fpas) ·
[Contract presenter](../../../../../tests/native/gui/contract/presenter.fpas) ·
[Contract runner](../../../../../tests/native/gui/contract/probe.fpas) ·
[Contract scenarios](../../../../../tests/native/gui/contract/scenarios.fpas) ·
[Session host test](../../../../../tests/native/gui/host/session.fpas) ·
[Session parity](../../../../../tests/native/gui/session/parity.fpas) ·
[Session lifecycle](../../../../../tests/native/gui/session/lifecycle.fpas) ·
[Session runner](../../../../../tests/native/gui/session/main.fpas) ·
[Headless driver](../../../../../tests/native/gui/renderer.fpas)
