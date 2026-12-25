# Language and platform limits

Use this page to distinguish language rules from implementation gaps.
The linked references give the full conditions.

## Language rules

| Situation | Supported approach |
| --- | --- |
| A binding has an obvious initializer | Still declare its type. [Inference](pascal/language/semantics.md) applies to expressions. |
| A closure needs a writable local | Pass the changing value as an argument and return the next value. See [capture rules](pascal/language/functions/closures.md#capture-rules). |
| A caller needs to recover from failure | Return [an option or result](pascal/language/error-handling/option-result.md). The language has no handler for a panic. |
| A caller needs only a side effect | Write `discard` before the function call. Both `check` and `build` reject an [unused function result](pascal/tools/corrections.md#use-the-return-value). |
| An operation needs a second resource owner | [Borrow the resource](pascal/language/error-handling/resources.md#ownership-and-borrowing-rules) for the duration of a call. |
| A parallel calculation needs external writes | Return values from the block. Perform the writes [after completion](pascal/language/concurrency/parallel.md#io-and-shared-state). |
| A calculation needs infinity or NaN | [Numeric types](pascal/language/basics/primitive-types.md) contain finite values. Represent exceptional outcomes explicitly. |

## Compiler and tooling gaps

- Run a build after a [source check](pascal/program-structure/cli/checking.md) to verify machine-code generation and linking.
- The [native emitter](pascal/program-structure/compiler/native-backend.md#scalar-ssa) supports up to 64 fields per record or variant construction and 64 captures per closure.
  The limit applies to constructions that remain after optimization. A type declaration alone can pass `fpas check`.
- Keep recursive generic applications finite. Expanding the type argument at each step can require [unbounded layouts](pascal/language/types/recursive.md#finite-values).

## Platforms and library boundaries

- Build on [x86-64 Linux or Windows](pascal/program-structure/projects/native-targets.md). Linux executables require glibc.
  See [runtime gaps](future/runtime-gaps.md#targets) for other targets and static linking.
- [Detached launches](pascal/std/process/child.md#detached-launch) return only a PID. Windows jobs can deny breakaway.
- Close local [pipeline endpoints](pascal/std/io/pipes.md#anonymous-streams) after launch so readers can observe EOF.
- Check the [HTTP limits](pascal/std/net/http.md#limits-and-redirects) before handling large responses.
- Compare [desktop and terminal widget availability](pascal/std/ui/inventory.md) before sharing a view.

[Handbook](pascal/README.md) · [Open work](future/README.md)
