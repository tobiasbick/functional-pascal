# `Std.Execution.Actors`

Import `Std.Execution.Actors` to isolate mutable state in a scoped actor owned by a [task scope](tasks.md).
Each actor processes messages one at a time in FIFO arrival order.
An idle actor holds no execution stack and consumes no task slot until a message or `Close` arrives.

| Routine | Behavior |
| --- | --- |
| `Spawn(Within, Initial, Handle, Options)` | Start a scoped actor in `Within` with state `Initial`, message handler `Handle`, and `SpawnOptions` (`Capacity`, `Placement`). |
| `Address(Target)` | Return a send-only `Ref of (Q, R, E)` for `Target`. |
| `Tell(Target, Request)` | Send `Request` to `Target` without waiting for a reply. Return `Accepted`, `Full`, or `Closed`. |
| `TellWhenReady(Target, Request)` | Wait for space. Return `true` when the actor accepts the request or `false` when its mailbox closes. |
| `Ask(Target, Request, TimeoutMs)` | Send `Request` to `Target` and wait at most `TimeoutMs` for its reply. Return `Replied(Outcome)`, `Busy`, `TimedOut`, or `Closed`. |
| `Close(Target)` | Stop admission. Queued requests finish in order before `Join` returns the final state. |
| `Stop(Target)` | Discard queued requests and cancel any active turn. `Join` returns `None`. |
| `Join(Target)` | Wait until `Target` stops. Return `Some(State)` after a normal drain, or `None` after `Stop` or cancellation. |

`Actor of (S, Q, R, E)` owns lifecycle control (`Address`, `Close`, `Stop`, `Join`).
`Ref of (Q, R, E)` grants send-only access through `Tell`, `TellWhenReady` and `Ask`.
It hides state and lifecycle operations.
`Placement` selects `Placement.Shared` (shared scope workers) or `Placement.Bound(Dispatcher)` for a [single-thread dispatcher](dispatchers.md).

## Rules

- Pass a positive `Capacity` in `SpawnOptions` and a positive `TimeoutMs` to `Ask`.
- `Ask` and `Tell` never wait for space. A full mailbox returns `Busy` from `Ask` and `Full` from `Tell`.
- `TellWhenReady` waits for admission only. Task cancellation stops the wait.
  Use `Tell` if the sender must also run the target's next turn.
- An error from `Handle` returns to `Ask` as `Replied(Error(...))`. The actor keeps running.
  `Tell` and `TellWhenReady` discard replies and errors.
- After `TimedOut`, the actor can still handle the request later. Its reply is discarded.
- Each turn processes up to 32 queued messages before yielding so other tasks and actors share workers fairly.
- If a full or closed dispatcher rejects a turn, the actor stops. `Join` returns `None`.
- If the actor discards a queued request, its waiting `Ask` returns `Closed`.
- `Stop` can interrupt a drain that `Close` started. It preserves a final state that the actor already published.
- Exiting `Within` cancels active turns and waits for their cleanup.
- Requests, replies, errors, and state follow the [mailbox](mailboxes.md) rules. They must not own resources.

## Example

```pascal run
program CountWords;

uses Std.Collections.TreeMap as TreeMap;
uses Std.Console as Console;
uses Std.Execution.Actors as Actors;
uses Std.Execution.Tasks as Tasks;

type Fault = error
  Refused;
end error;

type Counts = TreeMap.Table of (string, int64);

// Count one word and return its new count.
function Add(var State: Counts; Word: string): result of (int64, Fault);
begin
  const Count: int64 := case TreeMap.TryGet(State, Word) of
    when Some(const Value: int64): Value + 1;
    when None: 1;
  end case;
  TreeMap.Set(var State, Word, Count);
  return Ok(Count);
end function;

function Run(Within: Tasks.Scope): result of (int64, Fault);
begin
  const Words: Actors.Actor of (Counts, string, int64, Fault) := Actors.Spawn(
    Within, TreeMap.Empty(), Add, Actors.SpawnOptions(Capacity := 8)
  );
  const Ref: Actors.Ref of (string, int64, Fault) := Actors.Address(Words);
  for Word: string in ['actor', 'turn', 'actor'] do
    discard Actors.Tell(Ref, Word);
  end for;

  Actors.Close(Words);
  case Actors.Join(Words) of
    when Some(const Final: Counts):
      return Ok(TreeMap.Length(Final));
    when None:
      return Error(Fault.Refused);
  end case;
end function;

begin
  if Tasks.Run(Run, 2) = Ok(2) then
    Console.WriteLn('2 words');
  end if;
end;

end program;

```

The actor counts the words in arrival order. The program prints the number of distinct words.

```text stdout
2 words
```

## Verification

The [actor contract fixture](../../../../tests/fpas/std/execution/actors.fpas) covers replies, errors, timeouts, admission limits, shutdown, and 64 idle actors in a scope with two workers.
It also tests bound turns, rejected continuations, and queued requests at shutdown.
The [native runtime tests](../../../../tests/native/runtime/runtime.fpas) run it.

Source [Std.Execution.Actors](../../../../src/fpas/std/execution/actors.fpas).
