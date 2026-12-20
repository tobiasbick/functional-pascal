# `Std.Execution.Dispatchers`

Import `Std.Execution.Dispatchers` to run [bound actors](actors.md) on a single application-controlled OS thread, such as a GUI event loop or a thread-affine C library.

| Routine | Behavior |
| --- | --- |
| `AttachCurrent(Wake)` | Attach a dispatcher to the calling OS thread. `Wake` runs when a ready turn is queued. |
| `Enqueue(Target, Turn)` | Queue `Turn` on `Target` and invoke `Wake` if set. Return `false` if full or closed. |
| `Pump(Target)` | Run ready turns queued on `Target` without blocking. Return the number of turns executed. |
| `Close(Target)` | Reject future turns on `Target`. Queued turns can still drain in `Pump`. |

## Rules

- Call `Pump(Target)` only from the thread that owns `Target`.
- Each `Pump` call runs up to 64 ready turns so busy actors cannot starve the host event loop.
- Pass `Actors.Placement.Bound(Target)` in `Actors.SpawnOptions` to pin an actor to `Target`.
- Only one bound actor turn runs on `Target` at a time. A blocking C call inside a bound handler stalls other actors on the same dispatcher.

## Verification

The [actor contract fixture](../../../../tests/fpas/std/execution/actors.fpas) verifies `AttachCurrent`, wake notifications, `Pump`, and closing a bound actor.

Source [Std.Execution.Dispatchers](../../../../src/fpas/std/execution/dispatchers.fpas).
