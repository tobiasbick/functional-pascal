# Examples

These projects demonstrate the CLR language and actual .NET APIs. Each linked
README identifies its inputs, build/run workflow, and expected behavior. Package
the local SDK first using the [development workflow](../docs/build/development.md#build-an-fpas-application).

## Basics

| Example | Demonstrates |
| --- | --- |
| [Hello](basics/hello/README.md) | Minimal program, Console, and SDK project |
| [Loops](basics/loops/README.md) | Typed/repeat loops, extreme bounds, and async execution |
| [Units](basics/units/README.md) | Program and companion units with explicit imports |
| [Shared state](basics/shared-state/README.md) | Unit globals, initialization, delegates, and managed references |

## Types and data models

| Example | Demonstrates |
| --- | --- |
| [Data domains](types/data-domains/README.md) | Aliases, decimal, CLR enums, distinct values, and checked ranges |
| [Inventory model](types/inventory-model/README.md) | Records, defaults, private state, equality, and copy updates |
| [Game actions](types/game-actions/README.md) | Application variants and exhaustive payload matching |
| [Generic tree](types/generic-tree/README.md) | Recursive generic variants, inference, and cross-unit use |

## Functions

| Example | Demonstrates |
| --- | --- |
| [Local functions](functions/local-functions/README.md) | Lexical recursion, captures, and escaping delegates |
| [Generic pipeline](functions/generic-pipeline/README.md) | Generic routines, inference, and higher-order functions |

## .NET interop

| Example | Demonstrates |
| --- | --- |
| [Attributes](interop/attributes/README.md) | Real CLR metadata and JSON property naming |
| [Events](interop/events/README.md) | Actual .NET collection events and retained handler identity |
| [Type inspection](interop/type-inspection/README.md) | Type tokens, nominal identity, and generic parameters |

## I/O

| Example | Demonstrates |
| --- | --- |
| [Read a file](io/read-file/README.md) | StreamReader, exceptions, and deterministic disposal |
| [Directory inventory](io/directory-inventory/README.md) | Arguments, files, collections, static LINQ calls, and captured state |
| [HTTP effect](io/http-effect/README.md) | Deferred HTTP GET, response lifetime, typed failures, and a request deadline |
| [SQLite effect](io/sqlite-effect/README.md) | Deferred parameterized query with scoped database resources and a typed result |

## Numeric computation

| Example | Demonstrates |
| --- | --- |
| [Mandelbrot](numerics/mandelbrot/README.md) | Numeric calculations, casts, loops, and console rendering |

## User interfaces

| Example | Demonstrates |
| --- | --- |
| [GUI widget gallery](ui/gui/gallery/README.md) | Accepted graphical widgets, themes, responsive layout and modal focus |
| [Native CUI APIs](ui/gui/native-api/README.md) | Canvas wheel input, deferred labels and trace links/geometry |
| [Native CUI painting](ui/gui/painting/README.md) | Scoped drawing, Unicode measurement, cached images, fonts and theme metrics |
| [Native desktop commands](ui/gui/desktop-commands/README.md) | File/folder dialogs, close decisions, title updates and frame requests |
| [Editor commands and shortcuts](ui/gui/editor-commands/README.md) | Native editor navigation/find/marks, application bindings and optional widget labels/images |
| [Title bar](ui/gui/title-bar/README.md) | App-drawn title bar with a sidebar segment, window buttons and the native Windows frame |
| [TUI gallery](ui/tui/gallery/README.md) | Scrollable navigation, text and progress previews, themes and headless control |

## Related documentation

The [handbook example index](../docs/pascal/examples/README.md) contains additional
complete programs compiled and executed directly from Markdown. Verification is
owned by the [xUnit harness](../tests/README.md); examples are demonstrations,
while complete end-user applications belong under [apps](../apps/README.md).
