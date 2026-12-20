# Concurrency

Use `parallel` for concurrent initializers. Use [task scopes](../../std/execution/tasks.md) for concurrent I/O and work that can be cancelled.

| Topic | Description |
| --- | --- |
| [Parallel blocks](parallel.md) | `parallel ... end parallel;`, dependency inference, effect checking, cancellation and failure |
| [Data-parallel arrays](parallel.md#data-parallel-arrays) | Independent indexed computation over a runtime-sized range |

[Language reference](../README.md)
