# Shared integer cells

Use `Std.Execution.Atomics` when several [tasks](tasks.md) or [threads](threads.md) must update one integer.
A counter, a ticket dispenser and a publication flag each fit one cell.
Use a [mailbox](mailboxes.md) when a consumer must sleep until a value arrives.
Use an [actor](actors.md) when several fields must change together.

## Issue tickets

Each call to `FetchAddU64` returns the previous number. Two workers can issue tickets in any order.
The calling thread reads the final count after both workers finish.

```pascal run
program Tickets;

uses Std.Console as Console;
uses Std.Execution.Atomics as A;
uses Std.Execution.Threads as Threads;

type Fault = error
  Missing;
end error;

function Issue(Within: Threads.Scope): result of (uint64, Fault);
begin
  const Next: A.U64 := A.NewU64(0);
  const Worker: Threads.Handle of (uint64, Fault) := Threads.Start(
    Within,
    function(): result of (uint64, Fault) begin
      return Ok(A.FetchAddU64(Next, 1));
    end function,
    Threads.Options()
  );
  const Here: uint64 := A.FetchAddU64(Next, 1);
  const There: uint64 := try Threads.Join(Worker).Unwrap();
  if (Here = There) or (Here + There <> 1) then
    return Error(Fault.Missing);
  end if;

  return Ok(A.LoadU64(Next));
end function;

begin
  const Count: uint64 := Threads.Run(Issue, 1).Unwrap();
  Console.WriteLn($"tickets={Count}");
end;

end program;

```

```text stdout
tickets=2
```

## Choose a cell

Each constructor creates a separate cell. Copying a reference, passing it to a kernel or capturing it in a closure shares the same cell.
The storage stays at one address until the last strong reference goes away.
Read the payload before you compare values or use a value as a dictionary key.
The cell has no public fields, ordinary equality, array view or C pointer conversion.

| Type | Payload | Constructor | Read | Write |
| --- | --- | --- | --- | --- |
| `I32` | `int32` | `NewI32` | `LoadI32` | `StoreI32` |
| `U32` | `uint32` | `NewU32` | `LoadU32` | `StoreU32` |
| `I64` | `int64` | `NewI64` | `LoadI64` | `StoreI64` |
| `U64` | `uint64` | `NewU64` | `LoadU64` | `StoreU64` |

Use the same suffix for the following operations. The examples use `U64`.
All integer inputs and results have the payload type.

| Call | Effect and result | Order |
| --- | --- | --- |
| `NewU64(Initial)` | Create a cell containing `Initial`. | Initialize before sharing. |
| `LoadU64(Cell)` | Return the value read. | Acquire |
| `StoreU64(Cell, Value)` | Write `Value`. | Release |
| `ExchangeU64(Cell, Value)` | Write `Value` and return the old value. | Acquire-release |
| `FetchAddU64(Cell, Delta)` | Add `Delta` modulo the cell width and return the old value. Signed addition also wraps. | Acquire-release |
| `CompareExchangeU64(Cell, Expected, Desired)` | Return the observed old value. Write `Desired` exactly when that value equals `Expected`. | Acquire-release on success, acquire on failure |
| `Fence()` | Issue a sequentially consistent memory fence. | All such fences have one total order. |
| `Pause()` | Give the CPU a hint during a short retry loop. | None |

Compare-and-exchange is strong. A mismatch gives you the new input for a retry.
Compute the next desired value from that input. A successful comparison cannot tell you whether another writer changed the value and then changed it back.

## Publish work

1. Initialize the data while one worker has exclusive access.
2. Use a release store to publish a ready flag.
3. Use an acquire load in the reader. When it sees the published value, the reader can observe the earlier writes.
4. Before reusing the data, wait for the reader to acknowledge completion or join the reader.

Keep the data alive throughout the handoff. The flag carries no ownership of other objects.
A pause does not yield to the scheduler or check cancellation.
Use a bounded wait or a mailbox for a wait that can take time.

Call the built-ins directly. Use an FPAS wrapper to pass an operation as a callback.
Atomic operations have observable effects, including unused reads, fences and pauses.
Keep them out of contracts, `parallel` initializers and `array.GenerateParallel`.

Use `fpas doc Std.Execution.Atomics` to list the signatures.
Use `fpas doc Std.Execution.Atomics.U64` to look up the cell type.
See [FPASM cells](../../program-structure/compiler/fpasm.md#atomic-cells) for kernel calls and [raw memory](../../program-structure/compiler/atomics.md#raw-memory) for runtime integration.
