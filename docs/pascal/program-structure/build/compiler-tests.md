# FPAS compiler conformance tests

Run the [compiler test project](../../../../tests/fpas/compiler/unit/compiler-tests.fpasproj)
from the repository root with the published FPAS compiler.

```sh
bin/fpas test --timeout-ms 600000 tests/fpas/compiler/unit/compiler-tests.fpasproj
```

Use `--filter` to select tests by case or unit name. The tests launch the
published native compiler. See [Running tests](../cli/testing.md#running-tests) for
discovery, reports, and timeouts.

The [native tests](../compiler/native-compiler.md#native-tests) run beside this project in
`fpas.workspace`. Run both suites with `bin/fpas test fpas.workspace`.

See [documentation examples](documentation-examples.md) for the handbook's
formatting, compilation and execution checks.

## Conformance units

The conformance tests live in topic folders beside the shared
[harness](../../../../tests/fpas/compiler/conformance/harness.fpas).

| Source | Coverage |
| --- | --- |
| [Wire encoding](../../../../tests/fpas/compiler/unit/byteblocks.fpas) | Byte order, snapshots, integer widths, string references, diagnostic records, and truncated fields |
| [Cache policy](../../../../tests/fpas/compiler/unit/cachepolicy.fpas) | Artifact names, preservation of unrelated files and directories during cache cleanup, policy limits, dead receipts and eviction |
| [Edit plans](../../../../tests/fpas/compiler/unit/editplan.fpas) | Ordering, UTF-8 byte ranges, overlap checks, and expected-text validation |
| [Exclusive updates](../../../../tests/fpas/compiler/unit/ssaexclusive.fpas) | Exclusive-load states, aliasing guards, nested updates, append folding, and exposed returns |
| [Numerics](../../../../tests/fpas/compiler/unit/numerics.fpas) | IEEE-754 binary floats, integer bounds and flags, and decimal rounding |
| [Input capture](../../../../tests/fpas/compiler/unit/inputcapture.fpas) | Hexadecimal fingerprint encoding, raw source bytes, shared archive fingerprints and conflicting observations across targets |
| [Harness](../../../../tests/fpas/compiler/conformance/harness.fpas) | Temporary directories, child process results, and fixture assertions |

### Language

Language rules, checks, and lowering.

| Source | Coverage |
| --- | --- |
| [Contracts](../../../../tests/fpas/compiler/conformance/language/contracts.fpas) | Contract checks, diagnostics, and frame state across closure compilation |
| [Pure functions](../../../../tests/fpas/compiler/conformance/language/purefunctions.fpas) | `pure function` declarations, value domain, closures, callbacks, generics, and diagnostics |
| [Pure cache transitions](../../../../tests/fpas/compiler/conformance/analysis/purecache.fpas) | Three-unit cache invalidation when private helpers or exported promises change |
| [Declarations](../../../../tests/fpas/compiler/conformance/language/declarations.fpas) | Declaration validation, subrange lowering, and malformed variant syntax |
| [Type aliases](../../../../tests/fpas/compiler/conformance/language/typealiases.fpas) | Alias cycles and forward references to recursive records |
| [Recursive types](../../../../tests/fpas/compiler/conformance/language/recursivetypes.fpas) | Finite values, recursive variants, and shared field types |
| [Binding syntax](../../../../tests/fpas/compiler/conformance/language/bindingsyntax.fpas) | Assignment tokens in named arguments and record updates |
| [Numeric types](../../../../tests/fpas/compiler/conformance/language/numerictypes.fpas) | Subrange bounds, array lengths, shifts in patterns, case coverage, and distinct types |
| [Arrays](../../../../tests/fpas/compiler/conformance/language/arrays.fpas) | Array factories and named arguments |
| [Generics](../../../../tests/fpas/compiler/conformance/language/generics.fpas) | Type inference and constraints |
| [Lexical rules](../../../../tests/fpas/compiler/conformance/language/lexical.fpas) | Keywords and identifiers |
| [Ownership](../../../../tests/fpas/compiler/conformance/language/ownership.fpas) | Scoped resources and borrow checks |
| [Owned results](../../../../tests/fpas/compiler/conformance/language/ownedresults.fpas) | Success transfers, postcondition borrows and release counts |
| [Option and result composition](../../../../tests/fpas/compiler/conformance/language/composition.fpas) | Generic error constraints, fresh success transfers and rejection of owned collection elements |
| [Parallel bindings](../../../../tests/fpas/compiler/conformance/language/parallelblocks.fpas) | Binding dependencies, capture checks, and effects |
| [Patterns](../../../../tests/fpas/compiler/conformance/language/patterns.fpas) | Variant names, payload fields, and coverage |
| [Reflection](../../../../tests/fpas/compiler/conformance/language/reflection.fpas) | Annotation validation and reflection operations |
| [Task scopes](../../../../tests/fpas/compiler/conformance/language/tasks.fpas) | Batches, cancellation, and cleanup |
| [Expressions](../../../../tests/fpas/compiler/conformance/language/expressions.fpas) | Operators, literal types, and expression diagnostics |
| [Foreign calls](../../../../tests/fpas/compiler/conformance/language/foreign.fpas) | Native C imports, opaque pointers, optional pointer conversion, and cleanup |
| [Generic C function pointers](../../../../tests/fpas/compiler/conformance/language/genericcpointers.fpas) | Callback signatures in generic routines, records, and enum payloads |
| [Initialization](../../../../tests/fpas/compiler/conformance/language/initialization.fpas) | Global initialization order and effect summaries across nested routines |
| [Routine flow](../../../../tests/fpas/compiler/conformance/language/routines.fpas) | Reachable returns, propagation with `try`, conditional expressions, short-circuit conditions, and loop exits |

### Language rules

Each test in this table checks one rule with `check` and with `build`. Both
commands must report the same diagnostics.
The shared rejection helper compares the full diagnostic text, including codes and locations, with a second check in the same directory.
The compile helper checks valid input before it builds the executable.
The [sample program](../../../../tests/fpas/compiler/conformance/rules/sample.fpas) declares the types and routines that the tests use.

| Unit | Coverage |
| --- | --- |
| [Annotations](../../../../tests/fpas/compiler/conformance/rules/annotations.fpas) | Annotation targets and arguments |
| [Declarations](../../../../tests/fpas/compiler/conformance/rules/declarations.fpas) | Records, enums, errors, methods, and globals |
| [Effects](../../../../tests/fpas/compiler/conformance/rules/effects.fpas) | Effects of release procedures, field defaults, and constraint methods, and routines that use later globals |
| [Expressions](../../../../tests/fpas/compiler/conformance/rules/expressions.fpas) | Calls, constructors, operators, and intrinsic members |
| [Patterns](../../../../tests/fpas/compiler/conformance/rules/patterns.fpas) | Case labels, payload patterns, and named constants |
| [Runtime](../../../../tests/fpas/compiler/conformance/rules/runtime.fpas) | Runtime routines and runtime entries |
| [Statements](../../../../tests/fpas/compiler/conformance/rules/statements.fpas) | Assignments, bindings, resources, and parallel blocks |

### Analysis

Diagnostics, syntax and semantic models, lint, and target directives.

| Source | Coverage |
| --- | --- |
| [Target directives](../../../../tests/fpas/compiler/conformance/analysis/targetdirectives.fpas) | Target-specific C imports, nested source selection, diagnostics, and tooling |
| [WebAssembly checks](../../../../tests/fpas/compiler/conformance/analysis/wasmtargets.fpas) | Target selection, restrictions, unit caches, project receipts and output protection |
| [Scalar builds](../compiler/wasm.md) | Internal builds, module structure, reproducibility and output ownership |
| [Lint](../../../../tests/fpas/compiler/conformance/analysis/lint.fpas) | Source structure, dependency cycles, JSON findings, and baselines |
| [Diagnostics](../../../../tests/fpas/compiler/conformance/analysis/diagnostics.fpas) | Source positions and build diagnostics |
| [Line index](../../../../tests/fpas/compiler/conformance/analysis/lineindex.fpas) | Fixed vector boundaries, excerpts and 64 deterministic [property cases](../../std/test/property.md) per run. Each case compares indexed UTF-8 byte positions with a scalar scan. |
| [Diagnostic codes](../../../../tests/fpas/compiler/conformance/query/diagnosticcodes.fpas) | Compare registered codes with source references, offline help and handbook tables. Negative tests verify the emitted codes. |
| [Diagnostic locations](../../../../tests/fpas/compiler/conformance/analysis/locations.fpas) | Source locations and recovery when a loop variable lacks its type |
| [Encoding](../../../../tests/fpas/compiler/conformance/analysis/encoding.fpas) | Input encoding and invalid UTF-8 |
| [Syntax trees](../../../../tests/fpas/compiler/conformance/analysis/syntaxast.fpas) | Repository parsing, byte ranges, recovery, node pages, and tree equality after a cache round trip |
| [Semantic pages](../../../../tests/fpas/compiler/conformance/analysis/semanticpages.fpas) | Expression snapshots across page changes and flushes |
| [Semantic model](../../../../tests/fpas/compiler/conformance/analysis/semanticmodel.fpas) | Workspace coverage, type interning, scalar IDs, independent symbol and declaration snapshots, indirect effects, dynamic borrows, annotations, ordinal labels, and structured diagnostic parity |
| [Analysis boundary](../../../../tests/fpas/compiler/conformance/analysis/boundary.fpas) | Check diagnostic imports and test runner signatures before lowering. |
| [Diagnostic parity](../../../../tests/fpas/compiler/conformance/analysis/diagnosticparity.fpas) | Compare semantic diagnostics with CLI codes, source ranges and metadata |
| [Semantic types](../../../../tests/fpas/compiler/conformance/analysis/semantictypes.fpas) | Semantic type, ownership, generic constraint, subrange, external routine, and keyword diagnostics through `Compiler.Semantic.Driver.CheckContext` |

`EveryCodeHasANegativeTest` checks the [diagnostic registry](../cli/diagnostics.md#diagnostic-codes) against expectations in compiler conformance and native tests.
Use a literal code in a rejection, diagnostic assertion or runtime expectation, for example `Harness.RejectStatements('break;', ['FP3038'])`.
For a theory, pass the expected code from a separate inline data column to the assertion.
The check scans test source. It does not execute the cases or prove that the error path is reachable.
When adding a new assertion helper, register its expected argument position in `ExpectedArgument`.

### Build

Projects, workspaces, units, caches, runtime entries, and compiled programs.

| Source | Coverage |
| --- | --- |
| [Incremental checks](../../../../tests/fpas/compiler/conformance/build/incrementalcheck.fpas) | Receipt reuse, changes to shared dependencies, and blocked projects |
| [Namespaces](../../../../tests/fpas/compiler/conformance/build/namespaces.fpas) | Source discovery, exports, overlaps, and stale results after a file change |
| [Projects](../../../../tests/fpas/compiler/conformance/build/projects.fpas) | Program artifacts, test suites, workspace builds, and unit resolution |
| [Programs](../../../../tests/fpas/compiler/conformance/build/programs.fpas) | Compiled language fixtures, including [array factories](../../../../tests/fpas/compiler/array_factories.fpas), [syntax edge cases](../../../../tests/fpas/compiler/syntax_edge_cases.fpas), and [domain types](../../../../tests/fpas/compiler/types_extra.fpas) |
| [Runtime routines](../../../../tests/fpas/compiler/conformance/build/runtime/routines.fpas) | Raw memory, runtime routines, layout constants, and frame holds |
| [Runtime entries](../../../../tests/fpas/compiler/conformance/build/entries.fpas) | Runtime import bindings and rejected entry declarations |
| [Project output restoration](../../../../tests/fpas/compiler/conformance/build/restoration.fpas) | Deleted executables, changed input, cache damage and unrelated files at the destination |
| [SDK cache](../../../../tests/fpas/compiler/conformance/build/sdkcache.fpas) | Unit checksums, changed exports, source fallback, same-size archive replacements and changes before publication |
| [Unit cache](../../../../tests/fpas/compiler/conformance/build/unitcache.fpas) | Reuse across check and build, body and interface edits, cached diagnostics, symbol relocation, call substitutions, captures, corruption recovery, cache policy and package replacement before lowering |
| [Units](../../../../tests/fpas/compiler/conformance/build/units.fpas) | Unit resolution, unit paths, visibility, and import cycles |

### CLI

Commands, structured output, formatting, the SDK, and the toolchain.

| Source | Coverage |
| --- | --- |
| [CLI](../../../../tests/fpas/compiler/conformance/cli/commands.fpas) | Command parsing, help, native executable builds and direct execution, documentation lookup, [hello program](../../../../tests/fpas/compiler/hello.fpas), and project initialization |
| [Run](../../../../tests/fpas/compiler/conformance/cli/run.fpas) | Program arguments, streams, terminal input, exit status, cache reuse, executable cleanup, and SDK library lookup |
| [Structured output](../../../../tests/fpas/compiler/conformance/cli/outputmode.fpas) | Global JSON option, environment default, usage diagnostics, and output streams |
| [Cache CLI](../../../../tests/fpas/compiler/conformance/cli/cache.fpas) | Hash-based build receipts, CLI and environment cache precedence, automatic GC eviction, and `fpas cache show` and `clear` |
| [Formatting](../../../../tests/fpas/compiler/conformance/cli/formatting.fpas) | Format checking, diagnostics, preview output, and preservation of source bytes |
| [File browsing](../../../../tests/fpas/compiler/conformance/cli/browsing.fpas) | Path filters, UTF-8 matches, partial outlines, and cursors |
| [Affected tests](../../../../tests/fpas/compiler/conformance/cli/affected.fpas) | Import chains, saved plans, selection, and full runs |
| [File editing](../../../../tests/fpas/compiler/conformance/cli/editing.fpas) | Unit creation, exact matches, ranges, patches, and saved previews |
| [Formatting writes](../../../../tests/fpas/compiler/conformance/cli/formatwrite.fpas) | In-place formatting, source patterns, recursion, and per-file failures |
| [SDK](../../../../tests/fpas/compiler/conformance/cli/sdk.fpas) | JSON, path, and filesystem programs using the published SDK |
| [Toolchain](../../../../tests/fpas/compiler/conformance/cli/toolchain.fpas) | Project and workspace checks, artifact publication, test discovery, and JSON reports |

### Queries

Completion, paging, and query snapshots. The query commands are listed below the tables.

| Source | Coverage |
| --- | --- |
| [Completion](../../../../tests/fpas/compiler/conformance/query/completion.fpas) | Incomplete expressions, visible members, and expected argument types |
| [Paging](../../../../tests/fpas/compiler/conformance/query/paging.fpas) | Checked-source queries and test catalog snapshots |
| [Project query snapshots](../../../../tests/fpas/compiler/conformance/query/queryindex.fpas) | Shared unit cache, snapshot invalidation, and partial results |
The [SDK collection tests](../../std/collections/README.md#tests) run in the same test project.

Program fixtures cover [arguments](../../../../tests/fpas/compiler/arguments.fpas),
[byte I/O](../../../../tests/fpas/compiler/bytes.fpas), and
[unit imports](../../../../tests/fpas/compiler/modules/main.fpas).
The [test runner](../../../../tests/fpas/compiler/conformance/testing/runner.fpas) and
[test cache](../../../../tests/fpas/compiler/conformance/testing/cache.fpas) tests run
programs that use the [SDK test suite](../../../../tests/fpas/std/test/suite.fpas).

Query tests cover [callees](../../../../tests/fpas/compiler/conformance/query/callees.fpas),
[callers](../../../../tests/fpas/compiler/conformance/query/callers.fpas),
[definitions](../../../../tests/fpas/compiler/conformance/query/definitions.fpas),
[symbols](../../../../tests/fpas/compiler/conformance/query/find.fpas),
[source positions](../../../../tests/fpas/compiler/conformance/query/inspect.fpas),
[references](../../../../tests/fpas/compiler/conformance/query/references.fpas),
[rename](../../../../tests/fpas/compiler/conformance/query/rename.fpas),
[checked transformations](../../../../tests/fpas/compiler/conformance/query/transformations.fpas),
[refactor apply](../../../../tests/fpas/compiler/conformance/query/refactorapply.fpas), and
[types](../../../../tests/fpas/compiler/conformance/query/types.fpas).

The harness creates temporary files in `.bootstrap/conformance/` and removes
each test directory when its owner goes out of scope. Its assertions check
process status and output independently. It resolves standalone test fixtures
under `tests/fpas/`.

## Fixture APIs

These fixtures exercise compiled programs during integration tests.

- [Core features](../../../../tests/fpas/compiler/core_features.fpas) cover mutable bindings, casts, and collections.
- [Language completion](../../../../tests/fpas/compiler/language_completion.fpas) covers generic routines and expressions.
- [Loops](../../../../tests/fpas/compiler/loops.fpas) cover counted and conditional iteration.
- [Character fixture](../../../../tests/fpas/compiler/characters.fpas) covers Unicode scalar values and string iteration.
  The [character tests](../../../../tests/native/text/characters.fpas) run the fixture and invalid input checks with both compilers.
- [Option patterns](../../../../tests/fpas/compiler/option_cases.fpas) and [scalar patterns](../../../../tests/fpas/parser/patterns.fpas) cover case matching.
- [Case arms](../../../../tests/fpas/compiler/cases.fpas), [variant payloads](../../../../tests/fpas/compiler/payload_cases.fpas), and [result payloads](../../../../tests/fpas/compiler/result_cases.fpas) cover typed pattern bindings.
- [Inexact conversion](../../../../tests/fpas/runtime/inexact-integer-conversion.fpas) checks that both commands reject an unrounded float before code generation.
- [Foreign calls](../../../../tests/fpas/compiler/ffi.fpas) exercise native calls and library fallback.
- [FFI bindings](../../../../tests/fpas/compiler/ffibindings.fpas) import a native test function.
- [Generic unit](../../../../tests/fpas/compiler/generics-unit/genericunit.fpas) supplies a generic record and routine.
- [Payload](../../../../tests/fpas/compiler/generics-unit/payload.fpas) supplies a concrete type and routine used during deferred specialization.
- [Core unit](../../../../tests/fpas/compiler/modules/demo/core.fpas) and
  [wrapper unit](../../../../tests/fpas/compiler/modules/demo/wrapper.fpas) exercise initialization, imports, and visibility.
- [Geometry unit](../../../../tests/fpas/compiler/record-methods/geometry.fpas) exercises record methods and private members.
- [Reflection API](../../../../tests/fpas/compiler/reflection/example/api.fpas) exercises annotation retention, member metadata, and bound routine arguments.

| Fixture group | Source files |
| --- | --- |
| Functions and control flow | [Routines](../../../../tests/fpas/compiler/routines.fpas), [closures](../../../../tests/fpas/compiler/closures.fpas), [control flow](../../../../tests/fpas/compiler/control.fpas), [globals](../../../../tests/fpas/compiler/globals.fpas) |
| Types and members | [Records](../../../../tests/fpas/compiler/records.fpas), [record methods](../../../../tests/fpas/compiler/record-methods/main.fpas), [enum payloads](../../../../tests/fpas/compiler/payload_enum_values.fpas) |
| Contracts and borrows | [Contracts](../../../../tests/fpas/compiler/contracts.fpas), [contract order](../../../../tests/fpas/runtime/contract-order.fpas), [borrows](../../../../tests/fpas/compiler/borrows.fpas), [static overlap](../../../../tests/fpas/sema/overlapping-borrow.fpas), [dynamic overlap](../../../../tests/fpas/runtime/dynamic-borrow-overlap.fpas) |
| Numeric diagnostics | [Literal range](../../../../tests/fpas/sema/literal-range.fpas), [numeric bounds](../../../../tests/fpas/sema/numeric-boundaries.fpas), [mixed types](../../../../tests/fpas/sema/mixed-numeric.fpas), [integer division with `/`](../../../../tests/fpas/sema/integer-slash.fpas), [overflow](../../../../tests/fpas/runtime/arithmetic-overflow.fpas) |
| Strings and expressions | [Text literals](../../../../tests/fpas/lexer/text.fpas), [unterminated string](../../../../tests/fpas/lexer/unterminated-string.fpas), [postfix expressions](../../../../tests/fpas/parser/postfix.fpas), [evaluation order](../../../../tests/fpas/runtime/evaluation-order.fpas) |
| File syntax | [Missing program closer](../../../../tests/fpas/parser/missing-program-closer.fpas), [missing unit closer](../../../../tests/fpas/parser/missing-unit-closer.fpas), [invalid program closer](../../../../tests/fpas/parser/old-program-closer.fpas), [reserved underscore](../../../../tests/fpas/parser/reserved-underscore.fpas), [trailing token](../../../../tests/fpas/parser/trailing-token.fpas) |
| Resource lifetime | [Cleanup](../../../../tests/fpas/runtime/resource-cleanup.fpas), [cleanup failure](../../../../tests/fpas/runtime/resource-cleanup-failure.fpas), [task cleanup failure](../../../../tests/fpas/runtime/task-cleanup-failure.fpas), [resource escape](../../../../tests/fpas/sema/resource-escape.fpas) |
| Parallel bindings | [Dependency cycle](../../../../tests/fpas/sema/parallel-cycle.fpas), [forbidden effect](../../../../tests/fpas/sema/parallel-effect.fpas), [unknown effect](../../../../tests/fpas/sema/parallel-unknown-effect.fpas) |

Some tests depend on literal source bytes, including encoding, token spelling,
newline format, or diagnostic positions. Preserve those bytes when changing
the surrounding test documentation. See [diagnostic coordinates](../cli/cli.md#compiler-diagnostics).
