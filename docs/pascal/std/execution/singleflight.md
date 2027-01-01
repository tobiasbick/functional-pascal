# `Std.Execution.SingleFlight`

Import `Std.Execution.SingleFlight` to deduplicate concurrent calls that share the same string key.
Only one execution runs per active key. Concurrent callers wait for that execution and share its outcome.

| Routine | Behavior |
| --- | --- |
| `Open()` | Return a new empty `Group of (T, E)`. |
| `Call(G, Key, Work)` | Run `Work` as leader or wait for the active flight for `Key`. |
| `CallWithin(G, Key, TimeoutMs, Work)` | Run `Work` if idle, or wait up to `TimeoutMs` milliseconds as a follower. |
| `InFlightCount(G)` | Return the number of keys currently in flight. |
| `Close(G)` | Close `G` and wake waiting followers with `Outcome.Closed`. |

`Outcome of (T, E)` has five variants:
`Value(Result)`, `Failed(Cause)`, `LeaderCancelled`, `TimedOut`, and `Closed`.

## Rules

- The key is removed immediately when the leader returns, cancels, or faults.
  A later call for the same key runs a fresh execution.
- Cancelling or timing out a follower removes only that follower.
  The leader continues and all remaining callers still receive the leader's result.
- If the leader cancels or faults, waiting followers wake with `Outcome.LeaderCancelled`.
- For a follower, `CallWithin` waits at most `TimeoutMs` milliseconds before returning `Outcome.TimedOut`.
- For the leader (the first caller for an idle key), `CallWithin` runs `Work` to completion.
- Copies of a `Group` share the same in-flight table.

## Example

```pascal run
program UseSingleFlight;

uses Std.Console as Console;
uses Std.Execution.SingleFlight as SingleFlight;

type Fault = error
  Failed;
end error;

begin
  const Group: SingleFlight.Group of (int64, Fault) := SingleFlight.Open();
  const Result: SingleFlight.Outcome of (int64, Fault) := SingleFlight.Call(
    Group, 'answer', function(): result of (int64, Fault) begin
      return Ok(42);
    end function
  );
  Console.WriteLn($'ok={Result is SingleFlight.Outcome.Value(42)}');
end;

end program;

```

```text stdout
ok=true
```

## Verification

The [single-flight tests](../../../../tests/fpas/std/execution/sync/singleflight.fpas) check deduplication,
key removal after completion, cancelling one follower while remaining callers still receive the result,
leader error propagation, leader cancellation, and `Close`.

Source [Std.Execution.SingleFlight](../../../../src/fpas/std/execution/singleflight.fpas).
