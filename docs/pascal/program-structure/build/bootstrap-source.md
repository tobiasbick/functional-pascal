# Stage 1 language tests

Stage 1 runs the [full compiler and CLI](compiler-source.md#entry-points) from a [C11 snapshot](snapshot.md).
The [native bootstrap](bootstrap.md) builds the runtime archive and a native compiler with this executable.
The suites below check the language implementation in the snapshot against the same programs that the published SDK accepts or rejects.
See [array tests](bootstrap-arrays.md) and [atomic tests](bootstrap-atomics.md) for storage and memory operations.

## Tests

[Canonical syntax tests](../../../../tests/bootstrap/canonicaltests.fpas) check record updates, text concatenation, generic lists,
program and loop endings, and argument order with both compilers.

[Where clause tests](../../../../tests/bootstrap/wheretests.fpas) compare both compilers on
[generic type constraints](../../language/types/generics.md#type-constraints).
They check the position of clauses, required semicolons, and combinations with record conformance and routine contracts.

[Library tests](../../../../tests/bootstrap/librarytests.fpas) compare both compilers on
[C library blocks](../../language/functions/c-imports.md#library-declarations).
They check base names, ordered file lists, and diagnostics for invalid declarations.

[Payload tests](../../../../tests/bootstrap/payloadtests.fpas) compare both compilers on
[`Some`, `Ok`, and `Error`](../../language/error-handling/option-result.md).
They check positional arguments and patterns, reject named payloads, and check that
declared field and parameter names still work.

[Panic tests](../../../../tests/bootstrap/panictests.fpas) check that
[`panic`](../../language/error-handling/option-result.md#panic) takes one string expression in parentheses.
They compare syntax and type diagnostics and check the runtime message from both compilers.

[Closure tests](../../../../tests/bootstrap/closures.fpas) run the
[shared closure program](../../../../tests/fpas/compiler/closures.fpas) with Stage 1.
They compare diagnostics for misplaced semicolons, local routine declarations in closures,
and direct calls to closure literals with the diagnostics from the published compiler.

[Bootstrap generics tests](../../../../tests/bootstrap/genericstests.fpas) use
`fpas test` to run Stage 1 directly. They run the shared
[generics program](../../../../tests/fpas/compiler/generics.fpas),
[cross-unit program](../../../../tests/fpas/compiler/generics-unit/main.fpas),
and [SDK fixture](../../../../tests/bootstrap/generics.fpas), and check that
invalid generic declarations and calls produce source diagnostics.
They also check shared and recursive layouts, unit scope, and callable parameter names.

[Bootstrap pattern tests](../../../../tests/bootstrap/patternstests.fpas) run
the shared conformance programs and a [bootstrap fixture](../../../../tests/bootstrap/patterns.fpas).
They check nested coverage, guard evaluation, constant ranges, and resource cleanup.

[Bootstrap bit tests](../../../../tests/bootstrap/bitstests.fpas) run the shared
compiler and runtime fixtures and a [bootstrap fixture](../../../../tests/bootstrap/bits.fpas).
They cover [integer bit selection](../../language/basics/operators.md#bits-and-slices),
nested assignments through fields and exclusive borrows, selector evaluation
order, and compile-time and runtime bounds diagnostics.

[Bootstrap loop tests](../../../../tests/bootstrap/loopstests.fpas) cover both
iteration directions at each integer type limit. They reject loops that copy owned elements. The
[loop fixture](../../../../tests/bootstrap/loops.fpas) exercises subranges, bound
evaluation, and loop control.

[Bootstrap block tests](../../../../tests/bootstrap/blockstests.fpas) check nested
scopes, empty blocks, and invalid syntax. The
[block fixture](../../../../tests/bootstrap/blocks.fpas) checks cleanup order at the
end of a block and on `return`, `try`, `break`, and `continue`.

[Bootstrap statement tests](../../../../tests/bootstrap/statements.fpas) compare both stages on
branch bodies, expression statements, operator precedence, and record fields.
They check when a recursive call lets execution reach the end of a function.

[Name tests](../../../../tests/bootstrap/names.fpas) check program names, unit qualifiers,
duplicate declarations, and access to private record members.

[Argument tests](../../../../tests/bootstrap/arguments.fpas) check argument order, callback
aliases, and method receivers. They reject overlapping exclusive borrows.

[Contract tests](../../../../tests/bootstrap/contracts.fpas) check indirect calls and result bindings.
They check that a `try` exit ends argument borrows before the postconditions run.

[Pure function tests](../../../../tests/bootstrap/purefunctions.fpas) check that Stage 1 parses `pure function` declarations, methods, nested functions, and function types, and rejects invalid modifier combinations.

[Literal tests](../../../../tests/bootstrap/literals.fpas) check conversions, enum ordinals,
error messages, and strings with embedded zero bytes.

[Bootstrap initialization tests](../../../../tests/bootstrap/initialization.fpas) check direct and indirect
global access, writes, `var` arguments, parallel bindings, and cleanup.

[Bootstrap if-expression tests](../../../../tests/bootstrap/ifexpr.fpas) run
the [if-expression fixture](../../../../tests/bootstrap/if_expr.fpas). One `elsif`
chain evaluates only the selected condition and branch. The tests reject a
branch type mismatch, a missing `else`, and a nested `else if` without its own
`end if`.

[Bootstrap C import tests](../../../../tests/bootstrap/foreigntests.fpas) compile the
[C import fixture](../../../../tests/bootstrap/foreign.fpas) and a generated unit.
The fixture calls a host process routine and allocates a C pointer.
Stage 1 parses C union declarations as opaque pointer targets.
The tests specialize generic C pointers. They reject public and unknown libraries,
name conflicts, and invalid C signatures.

[Bootstrap annotation tests](../../../../tests/bootstrap/annotationstests.fpas) compile the
[annotation fixture](../../../../tests/bootstrap/annotations.fpas) and a generated unit.
The fixture applies annotations to types, fields, methods, and routines.
The tests reject an invalid literal, a missing element, a bad policy, and a
constructed annotation value.

[Bootstrap directive tests](../../../../tests/bootstrap/directivestests.fpas) run the
[directive fixture](../../../../tests/bootstrap/directives.fpas) and a generated
source file. The fixture selects the host operating system and ignores an
inactive branch. The generated source keeps directive text inside a multiline
string and joins a character code after a line break. The tests reject an
unmatched directive, a bad condition, and an active `#error`.

[Bootstrap parallel tests](../../../../tests/bootstrap/parallelblocks.fpas) reuse the
[compiler graph](../../../../tests/fpas/compiler/parallel.fpas),
[dependency graph](../../../../tests/fpas/sema/parallel-graph.fpas), and
[runtime failure](../../../../tests/fpas/runtime/parallel-failure.fpas) fixtures.
The [bootstrap graph](../../../../tests/bootstrap/parallel.fpas) exercises typed
specializations, closure captures, and nested graphs. Additional cases reject
invalid declarations, capture attempts, cycles, and forbidden effects.

[Intrinsic tests](../../../../tests/bootstrap/intrinsictests.fpas) exercise
[result and character intrinsics](../../../../tests/bootstrap/intrinsics.fpas),
directory listings, reflection, and nested `Unwrap` calls.

[Ownership tests](../../../../tests/bootstrap/ownership.fpas) check resource updates and
[arrays of resources](../../../../tests/fpas/compiler/owned_array_factories.fpas).
They also check nested field access and `try` with an owned error.

### Reflection tests

The [bootstrap reflection program](../../../../tests/bootstrap/reflection.fpas)
uses the shared [annotated API](../../../../tests/fpas/compiler/reflection/example/api.fpas).
It checks type and member descriptors, annotation defaults, ordering and
retention, routine discovery, and argument bindings.

The suites launch Stage 1 through the [bootstrap test harness](../../../../tests/bootstrap/harness.fpas).
