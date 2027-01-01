# `Std.Ui.Mvu`

Model–View–Update (MVU) separates application state from presentation. An
update receives the current model and a message. The update returns the next
model and an ordered array of commands. The host routes input, builds a view
from the model, and renders that view. Desktop, terminal, web, and headless
hosts can use the same session API.

## Drive a session

Save this example as `counter.fpas`. Run `fpas run counter.fpas`. Expect `Count = 3`.

Create a session with `Start(InitialModel, Update, NotifyHost, Capacity)`.
The session type declares the model, message, raw input, and host request types.
Set a positive `Capacity` for the shared FIFO. Supply an update routine and a
routine that handles host requests with the committed model.

```pascal run
program Counter;

uses Std.Console as Console;
uses Std.Ui.Mvu as Mvu;

type Session = Mvu.Session of [int64, int64, string, string];

type Transition = Mvu.Transition of [int64, int64, string];

function Update(Model: int64; Added: int64): Transition;
begin
  return Transition(Model := Model + Added);
end function;

procedure Notify(Model: int64; Request: Mvu.HostRequest of [string]);
begin
  discard Model;
  discard Request;
end procedure;

begin
  var State: Session := Mvu.Start(0, Update, Notify, 8);
  discard Mvu.Post(var State, 3);
  discard Mvu.Advance(var State);
  if Mvu.Model(State) = 3 then
    Console.WriteLn('Count = 3');
  end if;

  Mvu.Close(var State);
end program;

```

```text stdout
Count = 3
```

| Operation | Behavior |
| --- | --- |
| `Send` | Add raw host input to the mailbox. |
| `Post` | Add an application message to the mailbox. |
| `Advance` | Process one item in FIFO order. Return `Step.Input(Value)`, `Step.Idle`, `Step.Updated`, or `Step.Stale`. |
| `Dispatch` | Apply an application message immediately on the owner. Use this after routing `Step.Input`. |
| `TakeFocus` | Consume the most recent focus request for the next view. |
| `TakeScroll` | Consume the desktop scroll requests in dispatch order. |
| `Model` | Read the last committed model. |
| `Snapshot` | Read lifecycle, mailbox capacity and count, work status, and discarded replies. |
| `Close` | Stop admission, discard the mailbox, and invalidate pending and claimed work. |

Use one owner for every session operation. Marshal work from other producers
to that owner with the host's queue or event loop. Keep `Update` and
`NotifyHost` short. Return to the owner loop before invoking the session again.

`Send` and `Post` return `Accepted`, `Full`, or `Closed`. On `Full`, wait until
the owner advances the session, then retry. `Advance` returns `Step.Idle` for an
empty mailbox, `Step.Updated` after applying a message, or `Step.Stale` for an
invalidated reply.

## Host requests

An update can return `Command.Host(Request)`. The session commits the next
model before it delivers each request to `NotifyHost`.

- Use `HostRequest.Control(HostAction.Focus(Id))` to request focus on a host element.
  The host can consume the latest ID with `TakeFocus(var State)`. The
  [terminal host](tui/host.md) uses it when rendering the next frame.
- Use `HostRequest.Control(HostAction.Close)` to close the session and notify the host.
- Use `HostRequest.Control(HostAction.Scroll(Request))` to move a desktop scroll area.
  The desktop host consumes each request once before drawing. See [scroll areas](gui/layout.md#scroll-areas-and-cards).
  Command processing ends after the close request.
- Use `HostRequest.Custom(Value)` for an action defined by the host. The last
  type parameter of `Session` declares the type of `Value`.

## Deferred work

Return `Command.Start(Id, Work)` to schedule a callable that returns a message.
Use a nonempty ID. A new command with the same ID replaces the previous run.
Use `Command.Cancel(Id)` to invalidate a run and any unconsumed replies.

Return `Command.StartStream(Id, Work)` when the job reports progress.
`Work` takes an `Emit: procedure(Value: TMsg)` callback and returns
`option of [TMsg]`. Each call to `Emit` supplies an intermediate message.
Return `Some(Message)` to submit a final message or `None` to finish without
one. Call the emitter synchronously while the job runs. Use cancellation
points in long-running work so the host can stop it.

Use `Mvu.Generate(Next)` as the work routine for an indexed stream or subscription.
The named function `Next(Index: int64): option of [TMsg]` receives indices starting at zero.
Return `Some(Message)` to emit a message and advance one index. Return `None` to stop without a final message.
The [browser worker](../../program-structure/compiler/web.md#run-background-jobs) waits for admission between indices.
Other hosts run the generator synchronously on the calling thread. Check for cancellation in long-running producers.

Most hosts use [`Std.Ui.Mvu.Runner`](mvu/runner.md) to start jobs and deliver
progress and completion to the owner. A host with its own executor can
claim a job with `TakeWork(var State)` in scheduling order. Use `Run(Job)`
for a one-shot command or `RunWithReplies(Job, Emit)` for either job kind.
These calls run on the calling thread. Marshal intermediate messages to
the owner for `Reply(var State, Job, Message)`, and submit the optional final
message with `Complete(var State, Job, Result)` after cleanup.

If `Reply` or `Complete` returns `Full`, keep the message and retry after the
owner frees mailbox space. Retrying completion uses the existing result.
Each job's generation associates its replies with a specific run. `Advance`
discards queued replies when the application cancels or replaces that run.
In a headless test, pass a synthetic message to `Complete` to test the update
without running the job.

The host can inspect `Snapshot.Work` for `Cancelled` jobs and request
cancellation from its executor. Acknowledge each claimed job after execution
and cleanup finish. The session returns `Stale` for an invalidated completion
while open, or `Closed` after admission stops. During shutdown, `Snapshot`
reports `Closing` until the host acknowledges all claimed jobs.

## Subscriptions

Call `SetSubscriptions(var State, Describe)` on the owner. `Describe(Model)`
returns an array of `Mvu.Subscription of [TMsg]` records with an `Id` and a
streaming `Work` callable. The session evaluates it for the current model
and after each committed update. Supply distinct, nonempty IDs.

- A new ID starts a source. The callable can emit timer ticks, host events,
  directory changes, or network messages from the appropriate public API.
- An ID that is still selected keeps its original work. It stays selected
  after the callable finishes. Remove it in one commit and select it again
  in a later commit to restart it, or use a new ID when the source changes.
- A removed ID invalidates the source and queued replies. The runner
  cancels the task and acknowledges it after cleanup.

A subscription ID and a command ID can have the same spelling. A
`Command.Cancel` only cancels commands. Close stops both kinds of work.
Use `MapSubscriptions` to combine subscription lists from child slices.

In the desktop host, return streaming subscriptions in the `Work` field of
[the window subscriptions](gui/subscriptions.md).

## Composition

Use [`Std.Ui.Mvu.Composition`](mvu/composition.md) to route child commands and
messages through a parent session.

For interactive applications, run `fpas doc gui` or `fpas doc tui`.
Both hosts use the same boolean model and message in their first example.

<!-- repository-only -->
## Terminal timer

The [terminal example](../../../../examples/std/ui/mvu/terminal.fpas) runs a two-second timer.
Build and run it from the repository root in an interactive terminal.

```sh
bin/fpas build examples/std/ui/mvu/terminal.fpas ./timer
./timer
```

On Windows, run `.\bin\fpas.exe build examples\std\ui\mvu\terminal.fpas .\timer.exe`, then `.\timer.exe`.
Press `s` to start or restart the timer, `c` to cancel it, and `q` to quit.

The input task owns the terminal. It sends console events to the session owner through a bounded mailbox.
It polls the console with a zero timeout and parks between polls so other tasks can run.
The [runner](mvu/runner.md) starts the timer task and wakes the owner when
its report arrives. The owner advances the session and draws the model.
The runner cancels and settles the timer on cancellation, restart, or quit.
On quit, the input task's scope releases the terminal.

The [native terminal test](../../../../tests/native/process/mvuterminal.fpas) drives the example through Windows ConPTY or a Linux pseudoterminal.

```sh
bin/fpas test --filter Tests.Native.Process.MvuTerminal tests/native/native-tests.fpasproj
```

## Verification

Run the headless tests from the repository root.

```sh
bin/fpas test --std-root src/fpas/std tests/fpas/std/ui/mvu-tests.fpasproj
```

- [Session tests](../../../../tests/fpas/std/ui/mvu/session.fpas) cover FIFO order,
  backpressure, host requests, and close.
- [Job tests](../../../../tests/fpas/std/ui/mvu/jobs.fpas) cover deferred execution,
  progress, replacement, cancellation, and shutdown.
- [Composition tests](../../../../tests/fpas/std/ui/mvu/composition.fpas) cover
  task results and child command mapping.
- [Runner tests](../../../../tests/fpas/std/ui/mvu/runner.fpas) cover streaming, wakeups, subscriptions, and shutdown.
- The [headless fixture](../../../../tests/fpas/std/ui/mvu/fixture.fpas) runs the
  session without a renderer.

[Session source](../../../../src/fpas/std/ui/mvu.fpas) ·
[Host actions and session types](../../../../src/fpas/std/ui/mvu/types.fpas) ·
[Job tracking source](../../../../src/fpas/std/ui/mvu/jobs.fpas)
<!-- /repository-only -->
