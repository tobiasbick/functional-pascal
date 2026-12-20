# Terminal application host

## Interactive host

Import `Std.Ui.Tui.Host` and call `Run(InitialModel, Update, View, Settings)`.
`Update` returns an [MVU transition](../mvu.md). `View(Model, Size)` returns
a [terminal view](layout.md) at the current terminal size. `Settings` is a
`Std.Ui.Tui.Headless.Options` record. Its mailbox capacity defaults to 32
and must be positive. Its optional observer receives host requests after
the update commits the model.

`Run` opens the terminal, draws the first frame, and reads input until the
session closes. It restores the terminal before it returns. A normal exit
returns `Ok(true)`. An I/O or rendering failure returns
`RunError.Terminal(Cause)` or `RunError.Render(Cause)`.

The host renders each updated view into a complete cell grid.
It [compares the new grid with the last displayed grid](frames.md#terminal-output) and writes only the changed cells.
The first frame and a change in size require a full redraw.

The [MVU runner](../mvu/runner.md) executes deferred jobs as scoped tasks.
The terminal loop applies their messages and keeps handling input while
the tasks wait. Closing the terminal session cancels its remaining jobs.

See the [layout example](frames.md#terminal-example) for a complete program.
It opts in to `CloseOnQ` and uses the terminal width to choose its layout.

[Interactive host source](../../../../../src/fpas/std/ui/tui/host.fpas)

## Input and focus

The interactive and headless hosts share these defaults. Links follow the same rules as enabled buttons.

For application shortcuts, call `RunWithInput(InitialModel, Update, View, Settings, OnKey)`.
Pass `Some(KeyHandler(MapKey := Handler))` from `Std.Ui.Tui.Headless`.
In a headless session, assign the same value to `Session.OnKey` after `Start`.
The handler receives the committed model, focus ID, viewport and key or text event.
Return `Some(Message)` to dispatch a message instead of the default action.
Return `None` to keep the default action. Mouse, resize and input closure events bypass the handler.

| Input | Action |
| --- | --- |
| Tab or Shift+Tab | Move or wrap focus through visible links and enabled buttons. |
| Enter or Space | Activate the focused link or button. |
| Left mouse button | Focus and activate the link or enabled button at the pointer position. |
| Resize | Call `View` with the new size and lay out the frame again. |
| Escape, Ctrl+C, or input closed | Close the session. |
| Plain `q` with `CloseOnQ` enabled | Close the session. |

Focus starts on the first enabled visible button. The host keeps focus
by ID across renders. If that ID is no longer available, the host selects
the first enabled visible button. If there are no enabled visible buttons,
the frame has no focus. An update can request another ID through
`HostAction.Focus(Id)`. The host applies the last request if that ID is
enabled and visible. `HostAction.Close` ends admission immediately.

## Headless sessions

Import `Std.Ui.Tui.Headless`. Call
`Start(InitialModel, Update, View, Viewport, Settings)` to render the first
frame without a terminal. The caller owns the session and serializes
calls to it.

| Routine | Behavior |
| --- | --- |
| `Send(var State, Event)` | Queue a `Console.Event`. |
| `Post(var State, Message)` | Queue an application message in the same FIFO. |
| `Step(var State)` | Consume at most one queued item. Return `Idle`, `Unchanged`, `Rendered`, or `Closed`. |
| `Snapshot(State)` | Read the committed model, last rendered frame, focus ID, and MVU status. |
| `TakeWork(var State)` | Claim a deferred job for the caller's executor. |
| `Complete(var State, Job, Value)` | Acknowledge the job and optionally queue its final message. |
| `Close(var State)` | Stop admission, discard queued items, and invalidate work. |

On `Full`, step the session and retry the same input, message, or completion.
Use `Snapshot(State).Picture` with [frame queries](frames.md#inspect-a-frame)
to assert cells, styles, and controls. A render error stops admission and
leaves the last successful frame available for inspection. The model still
shows the last committed update. Finish cleanup for claimed jobs and
acknowledge them with `Complete` even after closing the session.

[Headless session source](../../../../../src/fpas/std/ui/tui/headless.fpas)

## Tests

Run `bin/fpas test tests/fpas/std/ui/tui-tests.fpasproj` to verify simulated
input, focus, resize, mailbox order, job completion, and render errors.
The [terminal layout script](frames.md#tests) checks the interactive loop.

[Headless session tests](../../../../../tests/fpas/std/ui/tui/headless.fpas) ·
[Control tests](../../../../../tests/fpas/std/ui/tui/controls.fpas)

The control tests run at 80 × 25 and 56 × 25 cells.
They check activation, disabled buttons, wide characters at link boundaries and focus after a resize.
They also check that menu items and tabs keep their selection markers when focus moves.
