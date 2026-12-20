# Language

Use these pages for native FPAS syntax and semantics. The [handbook](../README.md)
also covers the standard library, compiler, and tools.

| Area | Topics |
| --- | --- |
| [Basics](basics/README.md) | Primitive types, literal typing, bindings, operators, comments and lexical rules |
| [Control flow](control-flow/README.md) | `if`/`elsif`/`else` statements and expressions, loops, `break`, `continue`, `null` |
| [Functions](functions/README.md) | Routines, `var` borrows, closures, generic routines, `requires`/`ensures` contracts |
| [Types](types/README.md) | Records and methods, enums and error families, collections, generics, distinct types, subranges |
| [Pattern matching](pattern-matching/README.md) | `case` statements and expressions, `is` tests, guards, ranges, exhaustiveness |
| [Error handling](error-handling/README.md) | `option`, `result`, `try`, `panic`, `using const` resource ownership and cleanup |
| [Concurrency](concurrency/README.md) | Dependency-ordered `parallel` blocks, `array.GenerateParallel`, scoped tasks, failure and cancellation |

See [values, effects and type inference](semantics.md) for rules that apply across chapters.
Use [functional programming](../functional/README.md) to combine these features in one program.

[Getting started](../getting-started/README.md) · [Program structure](../program-structure/README.md) ·
[Formal grammar](../../specs/grammar.ebnf) · [Language and platform limits](../../limits.md)
