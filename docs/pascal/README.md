# Functional Pascal

FPAS is a functional-first Pascal language with selected Ada conventions.
The self-hosted compiler produces native executables. FPAS manages memory
and checks resource lifetimes. [Supported targets](program-structure/projects/native-targets.md)

## Start here

1. Build [Hello world](getting-started/hello-world.md).
2. Calculate a [receipt](getting-started/first-program.md) and [test and debug the project](getting-started/first-project.md).
3. Learn [functional programming](functional/README.md) with a weather report.

[Getting started](getting-started/README.md) · [Examples by task](examples/README.md) · [FPAS for agents](agents/README.md)

Build a [desktop or terminal application](std/ui/README.md) and compare [widget support](std/ui/inventory.md).

## Find help offline

Use the [SDK guides](program-structure/cli/api-lookup.md#sdk-guides) from a terminal with `fpas` on your path.

| Task | Command |
| --- | --- |
| List installed guides | `fpas doc --topics` |
| Read the language reference | `fpas doc language` |
| Inspect a declaration | `fpas doc Std.Console.WriteLn` |
| Get project and workspace schemas | `fpas doc projects --json` |
| Explain a diagnostic | `fpas doc FP5206` |

## Language reference

Read the chapters in order or open the topic you need. The grammar defines
the formal syntax. [Language index](language/README.md) · [Grammar](../specs/grammar.ebnf)

1. [Basics](language/basics/README.md) covers literals, bindings, and operators.
2. [Control flow](language/control-flow/README.md) covers branches and loops.
3. [Functions](language/functions/README.md) covers routines, borrows, closures, and contracts.
4. [Types](language/types/README.md) covers records, enums, collections, generics, and domain types.
5. [Pattern matching](language/pattern-matching/README.md) covers patterns, guards, and coverage.
6. [Error handling](language/error-handling/README.md) covers expected errors and resource cleanup.
7. [Concurrency](language/concurrency/README.md) covers parallel bindings and scoped tasks.

See [values, effects and type inference](language/semantics.md) and [language and platform limits](../limits.md).

## Build and use programs

- [Program structure](program-structure/README.md) for units, projects and workspaces
- [Tools](tools/README.md) for CLI commands, diagnostics, tests and performance measurements
- [Standard library](std/README.md) for SDK units

## Work on the compiler

[Architecture](../architecture/README.md) · [Build and distribution](../build/README.md)

The source map links implementation topics to their files. Follow the
`Documentation` comment in a source file to open the corresponding topic.
[Compiler source map](program-structure/build/compiler-source.md) · [Tests](program-structure/build/compiler-tests.md) · [Repository documentation](../README.md)
