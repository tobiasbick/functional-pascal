# Parallel blocks

A `parallel` block declares one or more explicitly typed `const` bindings whose
initializers form a dependency graph:

```pascal fragment=parallel-files
  parallel
    const MapData: result of (array of uint8, Fs.IoError) := Fs.ReadBytes(MapPath);
    const ConfigData: result of (array of uint8, Fs.IoError) := Fs.ReadBytes(ConfigPath);
    const BothOk: boolean := MapData.IsOk() and ConfigData.IsOk();
  end parallel;
```

Ready nodes may run concurrently. The enclosing scope receives all bindings only
after the entire block completes successfully.

## CPU budget

The native runtime can run independent compute-only initializers on worker
threads. It leaves one logical CPU available to the system when the process
can use more than one. A `cpu` clause can lower the limit for one block.

```pascal
program CpuBudget;

begin
  parallel cpu 50%
    const Left: int64 := 20 + 1;
    const Right: int64 := 7 * 3;
  end parallel;

  if Left <> Right then
    panic('Unexpected result');
  end if;
end;

end program;

```

The percentage must be a decimal integer from 1 to 100. The runtime rounds
the requested share of available logical CPUs down to at least one task.
The default budget remains the upper limit. With two available CPUs, the
limit is one task. With eight, the default is seven, and `cpu 50%` allows four.

The operating system assigns CPU time. Eligible nested blocks in an independent
task scope share its CPU budget. Read-only host I/O and other initializers that
cannot enter the CPU worker path use cooperative scheduling.
See [native scheduling](../../program-structure/runtime/native-execution.md#native-scheduling).

## Data-parallel arrays

Use [`array.GenerateParallel(Count, Item)`](../types/arrays.md#array-factories) when each result depends only on its index and immutable inputs.
The runtime splits the indices into contiguous ranges using the default CPU budget.
Each worker computes one range. The array keeps index order regardless of completion order.

The callback can use local mutable state and all [scalar operations in `Std.Math`](../../std/math.md#parallel-calculation).
It cannot access mutable globals, use atomic operations or perform host I/O, including file reads.
The compiler must be able to check the callback and its callees.

A count or available CPU budget of one runs serially. A call inside an active
task can use CPU workers within an independent task scope. The debugger,
profiler, and application runtime overrides run serially. Reachable dynamic C
imports restrict CPU workers to independent scopes.
A panic cancels sibling chunks through the same group failure path as other parallel work.

## Combine results

For a sum, histogram, or checksum with a defined merge operation, compute one partial result per index range.
Use `array.GenerateParallel` for the partial results and combine them in range order.
Use exact operations within their numeric range. Floating-point addition can round differently when you change the grouping.
For a result that must match a serial floating-point sum bit for bit, generate the terms in parallel and add them from left to right.

The example sums fixed-size blocks. It also checks empty input and a partial last block.

```pascal run
program SumBlocks;

uses Std.Console as Console;

const BlockSize: int64 := 64;

function Total(Values: array of int64): int64;
  function Partial(Block: int64): int64;
  begin
    const First: int64 := Block * BlockSize;
    var Sum: int64 := 0;
    for I: int64 := First to First + BlockSize - 1 do
      if I = Values.Length() then
        break;
      end if;

      Sum := Sum + Values[I];
    end for;

    return Sum;
  end function;

begin
  const Count: int64 := Values.Length() div BlockSize + (if Values.Length() mod BlockSize = 0 then
    0
  else
    1
  end if);
  var Sum: int64 := 0;
  for Item: int64 in array.GenerateParallel(Count, Partial) do
    Sum := Sum + Item;
  end for;

  return Sum;
end function;

begin
  if (Total([]) = 0) and (Total(array.CreateFilled(130, 1)) = 130) then
    Console.WriteLn('130');
  end if;
end;

end program;

```

```text stdout
130
```

Use [bounded I/O tasks](../../std/execution/tasks.md#bounded-batches) to load inputs or publish independent outputs.

## Dependencies and completion

- Every declaration in the block is visible to every initializer in the block,
  including forward references to later declarations.
- The compiler infers dependencies from resolved names (including references
  inside conditional branches and closures) and rejects dependency cycles.
- Initializers may read immutable bindings from the enclosing scope and the
  results of their dependencies.
- Initializers must complete with a value: `return`, `break`, `continue`, and
  top-level propagating `try` are rejected in an initializer (routines called by
  an initializer may use their own `return` and `try`).

## I/O and shared state

- A parallel initializer may compute, use its own local mutable state, and call
  routines the compiler verifies as pure or read-only (such as `Std.Io.Fs.ReadBytes`).
- The compiler checks effects transitively across called routines, closures,
  contracts, and resource `release` procedures.
- Parallel blocks forbid the following operations.
  - writes to files, console, or other external state (`Std.Console`, `Std.Io.Fs.WriteBytes`)
  - reading or writing shared mutable globals
  - [atomic operations](../../std/execution/atomics.md), raw memory access and FPASM span writes
  - unresolved indirect calls whose target effects cannot be proven
  - returning or escaping live resources out of an initializer
- Local `using const` resources acquired and released within one initializer are
  permitted when their acquisition, use, and `release procedure` satisfy the
  effect rules.

## Failure and cancellation

- Expected failures returned as `result` values count as normal completion and
  can be inspected by dependent nodes or after the block.
- On a runtime failure, the runtime stops launching pending nodes, cancels running
  nodes (checked at calls and loop back edges), waits for resource cleanup, and
  reports the earliest failing binding in source order as primary (with any
  other observed failures as related diagnostics and unstarted dependents as
  blocked nodes).
- Cancellation alone is not a failure and never interrupts cleanup.

The [parallel tests](../../../../tests/fpas/compiler/conformance/language/parallelblocks.fpas) check dependencies, effect restrictions, and cycles. See [concurrency](README.md) for deferred work.
