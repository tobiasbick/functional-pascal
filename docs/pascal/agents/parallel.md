# Parallel blocks

Use a `parallel ... end parallel;` block for independent or dependency-ordered computations.
See the [agent reference](README.md) for other tasks.

## Choose the operation

| Work | Use |
| --- | --- |
| Fixed computations with dependencies, scalar math, or independent file reads | `parallel` bindings |
| A runtime-sized array of independent computations, including scalar math | `array.GenerateParallel(Count, Item)`. Capture immutable inputs and return each item. |
| A list of file operations or child commands | [`Tasks.MapBounded(Inputs, Limit, Operation)`](../std/execution/tasks.md#bounded-batches). Give file and child batches separate limits. |
| I/O while the caller waits in a native C call | [`Threads.Run(Body, Limit)`](../std/execution/threads.md). Start threads or tasks in the body before the call. |
| One counter, ticket or publication flag shared by scoped workers | [Atomic cells](../std/execution/atomics.md) in `Tasks` or `Threads`. Keep atomic operations out of `parallel` and `array.GenerateParallel`. |
| An aggregate | Compute independent partials and [combine in range order](../language/concurrency/parallel.md#combine-results). Preserve serial addition order for bit-identical floating-point sums. |

Give each output file one writer. Handle child exit codes explicitly. Collect results before writing a shared stream or terminal frame.

## Syntax and dependencies

A `parallel` block contains one or more explicitly typed `const` declarations:

```pascal fragment=body
  parallel
    const Total: int64 := A + B;
    const A: int64 := 40;
    const B: int64 := 2;
  end parallel;
```

Use `parallel cpu 50%` to limit the block's CPU budget. The percentage must be
a decimal integer from 1 to 100. FPAS rounds the share down to at least one task
and caps it at the default budget. The default leaves one logical CPU for the
system when more than one is available. Eligible nested blocks in an
independent scope share the same CPU budget. Read-only I/O uses cooperative scheduling.

- All declarations in the block are mutually visible; an initializer may depend
  on bindings declared earlier or later in the same block.
- The compiler infers the dependency graph from resolved names (including
  closures and conditional branches) and rejects cycles.
- Ready nodes may run concurrently. The enclosing scope receives all bindings
  only after every node completes successfully.
- Initializers must complete with a value: `return`, `break`, `continue`, and
  top-level propagating `try` are forbidden inside an initializer (called
  routines may use their own `return` and `try`).

## Effect rules and failure handling

- Parallel initializers may compute, use local mutable state, and call routines
  the compiler verifies as pure or read-only (such as `Std.Io.Fs.ReadBytes`).
- Writes to files or console (`Std.Console`, `Std.Io.Fs.WriteBytes`), shared
  mutable globals, unresolved indirect calls, and returning/escaping live
  resources cause compile-time errors.
- Local `using const` resources acquired inside a single initializer are allowed
  when their acquisition, use, and `release procedure` satisfy the effect rules.
- If a node fails at runtime, the scheduler stops launching pending nodes, cancels
  running nodes, runs resource cleanup, and reports the earliest failing node in
  source order as primary. Expected failures returned as `result` values count
  as normal completion and can be handled by dependent nodes or after the block.

<!-- repository-only -->
The [parallel graph program](../../../tests/fpas/sema/parallel-graph.fpas) uses a forward dependency in a `parallel` block.

Details: [parallel blocks](../language/concurrency/parallel.md).
<!-- /repository-only -->

## Check dependent bindings

Place the assertion after the block. The third binding depends on both earlier results.

```pascal run
program AgentParallel;

uses Std.Console as Console;
uses Std.Test.Assert as Assert;

begin
  parallel
    const Width: int64 := 2 + 3;
    const Height: int64 := 8 - 1;
    const Area: int64 := Width * Height;
  end parallel;

  Assert.Equal(35, Area);
  Console.WriteLn('ok');
end;

end program;

```

```text stdout
ok
```
