# Tools

Start with `fpas env` to check the selected SDK. Use `fpas run main.fpas` for one program.
For a project with tests, follow the [receipt exercise](../getting-started/first-project.md).

| Tool | Purpose |
| --- | --- |
| [SDK environment](environment.md) | Check SDK paths, source overrides and the runtime archive |
| [Tests](../program-structure/testing.md) | Facts, parameterized theories, and the `fpas test` runner |
| [Terminal tests](../program-structure/terminal-testing.md) | Typed input and screen assertions for interactive executables |
| [Compiler CLI](../program-structure/cli.md) | Build and run a program, create a project, and inspect the SDK |
| [Check sources](../program-structure/checking.md) | Project checks and diagnostic corrections |
| [Compiler diagnostics](../program-structure/diagnostics.md) | Error codes, source ranges, and JSON fields |
| [Formatting](../program-structure/formatting.md) | Source selection, formatting rules, checks, and diffs |
| [Linting](../program-structure/lint.md) | Structural rules, thresholds, and baselines |
| [Progress](../program-structure/cli-progress.md) | Text and JSON Lines events on stderr |
| [Build caches](../program-structure/cache.md) | Cache size, expiry, inspection, and cleanup |
| [Standard library lookup](../program-structure/api-lookup.md) | Find SDK units, signatures, and examples |
| [Find and read files](../program-structure/browsing.md) | List paths, search text, read source, and outline declarations |
| [Create and edit files](../program-structure/editing.md) | Create units and tests, preview text edits, and apply patches |
| [Checked source queries](../program-structure/source-queries.md) | Definitions, references, calls, types, and paged search |
| [Debugging](../program-structure/debugging.md) | Source breakpoints, stepping, stack frames, and local bindings |
| [Profiling](../program-structure/profiling.md) | Routine timing, line hotspots, allocations, ARC, and structured findings |
| [Benchmarks](../program-structure/benchmarks.md) | Compiler self-build, collection, and string baselines for time, allocations, and binary size |
| [Select affected tests](../program-structure/affected-tests.md) | Trace imports and select tests by changed file or plan |
| [Change declarations](../program-structure/transformations.md) | Edit imports, update signatures and callers, and check saved edits |
| [Checked refactoring](../program-structure/refactoring.md) | Preview and apply a validated rename |
| [Correct a diagnostic](corrections.md) | Compare a failing source with a working program |
| [Documentation examples](../program-structure/documentation-examples.md) | Verify runnable examples and fragments |

[Program structure](../program-structure/README.md) · [SDK build](../../build/README.md) · [Handbook](../README.md)
