# Bootstrap compiler source

The C bootstrap compiler builds the first FPAS compiler and can compile
generic routines, records, enums, error families, annotations, and C bindings.
The compiler stores syntax, symbols, and instructions in blocks of memory.
It releases each token buffer after it checks the names in that unit.
It keeps source text for diagnostics and frees all storage on success or failure.

[Build and verify the bootstrap compiler](bootstrap.md)
[Array access and update analysis](bootstrap-arrays.md)
[Raw atomic memory operations](bootstrap-atomics.md)
[Self-hosted compiler source](compiler-source.md)

## Entry and state

| File | Responsibility |
| --- | --- |
| [main.c](../../../../src/bootstrap/main.c) | Command-line dispatch and compiler lifetime. |
| [diagnostic_codes.h](../../../../src/bootstrap/diagnostic_codes.h) | Public diagnostic prefixes for the standalone bootstrap. |
| [diagnostics.c](../../../../src/bootstrap/diagnostics.c) | Compute one-based lines and UTF-8 byte columns for diagnostics and reflection. Report errors and unwind compilation. |
| [prelude.c](../../../../src/bootstrap/prelude.c) | Register startup types and host imports. |
| [compiler.h](../../../../src/bootstrap/compiler.h) | Compiler state, symbol tables, and shared interfaces for allocation, parsing, lowering, and output. |
| [syntax.h](../../../../src/bootstrap/syntax.h) | Token, expression, pattern, and statement syntax nodes. |

## Frontend

The [unit resolver](../../../../src/bootstrap/frontend/unit.c) reports when an import requires the self-hosted [FPASM compiler](../compiler/fpasm.md).
Keep `.fpasm` out of the sources that the C compiler needs to build Stage 1.

| File | Responsibility |
| --- | --- |
| [frontend/directives.c](../../../../src/bootstrap/frontend/directives.c) | Select the active [target directive](../../language/basics/target-directives.md) branch and blank inactive source. |
| [frontend/lexer.c](../../../../src/bootstrap/frontend/lexer.c) | Tokenize the selected UTF-8 source into names, literals, and punctuation. |
| [frontend/parser.h](../../../../src/bootstrap/frontend/parser.h) | Token cursor and parsing interfaces shared by the frontend. |
| [frontend/parser.c](../../../../src/bootstrap/frontend/parser.c) | Token operations, positioned diagnostics, and the parser nesting limit. |
| [frontend/unit.c](../../../../src/bootstrap/frontend/unit.c) | Load program and unit files, resolve imports, and detect cyclic imports. |
| [frontend/annotation_parse.c](../../../../src/bootstrap/frontend/annotation_parse.c) | Parse annotation types, arguments, and literal defaults. |
| [frontend/annotations.c](../../../../src/bootstrap/frontend/annotations.c) | Check annotation policies and create reflection binding wrappers. |
| [frontend/declaration.c](../../../../src/bootstrap/frontend/declaration.c) | Prescan named types and parse type declarations. |
| [frontend/global.c](../../../../src/bootstrap/frontend/global.c) | Parse global variables, constants, and external data declarations. |
| [frontend/names.c](../../../../src/bootstrap/frontend/names.c) | Resolve type names and check unqualified names for conflicts. |
| [frontend/types.c](../../../../src/bootstrap/frontend/types.c) | Parse types, type parameters, and constraints. |
| [frontend/routine.c](../../../../src/bootstrap/frontend/routine.c) | Parse top-level and nested routines, methods, contracts, and closures. |
| [frontend/runtime.c](../../../../src/bootstrap/frontend/runtime.c) | Resolve runtime routine annotations and entry names. |
| [frontend/expression.c](../../../../src/bootstrap/frontend/expression.c) | Parse expressions, calls, postfix operators, and binary operations. |
| [frontend/foreign.c](../../../../src/bootstrap/frontend/foreign.c) | Parse private C libraries and external routine bindings. |
| [frontend/pattern.c](../../../../src/bootstrap/frontend/pattern.c) | Parse case patterns and selection blocks. |
| [frontend/statement.c](../../../../src/bootstrap/frontend/statement.c) | Parse nested blocks, branches, loops, assignments, and returns. |

Target directives select source for the build target before tokenization. The
compiler checks every directive and keeps one active branch. An active
`#error` stops compilation. Diagnostics use the original source location.

The compiler loads imports before it parses declarations.
Each unit records its range of types, routines, and globals in the compiler tables.
A qualified name selects a public declaration in the imported unit.

A string literal may span lines. Whitespace or a line comment may separate
adjacent quoted text and character codes. A character code accepts `_` between
decimal digits, as in `#8_364`. See
[string literals](../../language/basics/comments.md#string-literals-and-character-codes).
An error message requires one nonempty quoted string.

The bootstrap compiler parses annotation types and `@` applications.
It checks retention, target, repeatable, and BindArguments policies from
`Std.Reflection`.
Element values must be `string`, `boolean`, or `int64` literals.
`BindArguments` checks the annotation arguments as a procedure call.
The compiler rejects construction of an annotation type.
See [Annotations and reflection](../../std/reflection.md).

The `release` modifier introduces a resource release routine. A record can also
declare a field named `Release`. Only the first parameter of an instance method
can be `Self`. The `escaping` modifier requires a callback that the caller passes by value.

A record field or method is private unless its declaration says `public`.
All code in the declaring unit or program can access private members.
Importers can access only public members.
Name each field in a record constructor. A `with` update can assign each field once.
Enclose the update in parentheses before accessing a member or applying another update.

Each branch and loop body needs a statement. Use `null;` for an empty action.
A standalone block can be empty. Use `discard` to ignore a value.
A procedure call has no value and stands alone.

The bootstrap compiler parses `library`, `external`, `opaque`, and `cpointer`.
A C library is private to the program or unit that declares it.
Declare that library before an external routine names it.
An external routine has no body and accepts only value parameters.
Parameters accept int8 through int64, uint8 through uint64, float32, float64, string, and cpointer.
Results use the same types except string.
The compiler emits a wrapper that calls the native symbol.
An opaque type can appear only as the target of `cpointer`.
The compiler checks C pointers and imported routine signatures after it parses the unit.
These signatures can use types that the unit declares later.
When the compiler specializes a generic callback, it checks the parameter and result types again.
An external data binding cannot use a function pointer.
The bootstrap parser also accepts variadic C declarations and typed data
pointers in `const … external` declarations. Use the self-hosted compiler to
call variadic C functions and access those data bindings.
See [C imports](../../language/functions/c-imports.md).

## Type properties

| File | Responsibility |
| --- | --- |
| [types/properties.c](../../../../src/bootstrap/types/properties.c) | Determine resource ownership, storage types, and whether a type has finite values. |

Ownership and constraint checks visit each shared type once per search.
The compiler remembers which types have a finite value.
If a variant refers to the type under examination, another variant can still supply a finite value.

## Generics

The bootstrap compiler uses the same [type application and constraint syntax](../../language/types/generics.md)
and [routine inference rules](../../language/functions/generic-routines.md) as FPAS.
It checks declarations with abstract types, then reuses concrete layouts and
routine bodies for identical type arguments. Calls infer arguments from the
receiver, operands, and expected result or callable type. Type parameters and
partially inferred types stay in the frontend. Only concrete layouts and
routines reach native code generation. Each declaration keeps its own list of instances.

| File | Responsibility |
| --- | --- |
| [generics/types.c](../../../../src/bootstrap/generics/types.c) | Bind type parameters and instantiate records, enums, and errors with concrete fields. |
| [generics/constraints.c](../../../../src/bootstrap/generics/constraints.c) | Check built-in and user-defined constraints. |
| [generics/inference.c](../../../../src/bootstrap/generics/inference.c), [inference.h](../../../../src/bootstrap/generics/inference.h) | Infer type arguments from type structure and context, including deferred numeric literals. |
| [generics/routines.c](../../../../src/bootstrap/generics/routines.c) | Check and specialize routines by declaration, concrete type arguments, and lexical scope. |

## Lowering

| File | Responsibility |
| --- | --- |
| [lowering/emit.h](../../../../src/bootstrap/lowering/emit.h) | Emitter state and functions for type selection, register allocation, and instruction emission. |
| [lowering/emit.c](../../../../src/bootstrap/lowering/emit.c) | Allocate registers and emit and patch instructions. |
| [lowering/access.c](../../../../src/bootstrap/lowering/access.c) | Resolve field visibility and element types for indexed access. |
| [lowering/bindings.c](../../../../src/bootstrap/lowering/bindings.c) | Register local bindings and read local or global values. |
| [lowering/runtime.c](../../../../src/bootstrap/lowering/runtime.c) | Lower raw memory intrinsics and access to the runtime object bundle. |
| [lowering/hint.c](../../../../src/bootstrap/lowering/hint.c) | Infer expression and operand types from lexical context. |
| [lowering/reference.c](../../../../src/bootstrap/lowering/reference.c) | Resolve lexical names, qualified imports, and enum variants. |
| [lowering/function.c](../../../../src/bootstrap/lowering/function.c) | Compile routine bodies, contracts, cleanup, and returns. |
| [lowering/program.c](../../../../src/bootstrap/lowering/program.c) | Schedule global initializers, routine instances, and final analysis. |
| [lowering/expression.c](../../../../src/bootstrap/lowering/expression.c) | Lower expressions, aggregates, and member access. |
| [lowering/operators.c](../../../../src/bootstrap/lowering/operators.c) | Lower unary and binary operators, including complex arithmetic. |
| [lowering/constants.c](../../../../src/bootstrap/lowering/constants.c) | Fold scalar constants for patterns and integer selectors. |
| [lowering/builtin.c](../../../../src/bootstrap/lowering/builtin.c) | Lower built-in intrinsics, unwraps, and host-import calls. |
| [lowering/bits.c](../../../../src/bootstrap/lowering/bits.c) | Read and update integer bits and slices with shared scalar IR operations. |
| [lowering/call.c](../../../../src/bootstrap/lowering/call.c) | Resolve calls and construct records and variants. |
| [lowering/arguments.c](../../../../src/bootstrap/lowering/arguments.c) | Match arguments to parameters and populate register windows in source order. |
| [lowering/collections.c](../../../../src/bootstrap/lowering/collections.c) | Lower array factories, collection intrinsics, and constructor callables. |
| [lowering/numeric.c](../../../../src/bootstrap/lowering/numeric.c) | Convert exact literals to their resolved numeric storage format. |
| [lowering/place.c](../../../../src/bootstrap/lowering/place.c) | Lower writable storage paths, assignments, and exclusive borrows. |
| [lowering/propagation.c](../../../../src/bootstrap/lowering/propagation.c) | Lower `try` for options and results through the routine's cleanup and return path. |
| [lowering/selection.c](../../../../src/bootstrap/lowering/selection.c) | Lower case arms with shared bindings, guard branches, and result joins. |
| [lowering/statement.c](../../../../src/bootstrap/lowering/statement.c) | Emit blocks, branches, bindings, and conditional loops. |
| [lowering/iteration.c](../../../../src/bootstrap/lowering/iteration.c) | Emit counted loops and collection iteration, including cursor calls. |

Standalone `begin ... end;` blocks use the same lexical scope and cleanup rules
as branch and loop bodies. Resources owned by the block are released when
control leaves it.

The compiler evaluates arguments in source order. It reports `FP3062` if
two `var` arguments use the same field or one includes the other.
A later argument cannot read a binding that an earlier `var` argument reserves.
The runtime checks whether evaluated indices select the same element.

Postconditions see the routine parameters, captures, and any result binding.
The compiler hides body locals while it emits a postcondition.
It restores all body locals before it compiles the next path after a `return` or `try`.

[Counted loops](../../language/control-flow/loops.md#counted-for) use their declared
integer width for comparison and stepping. For a subrange counter, the bootstrap
checks both bounds during evaluation, steps in `int64`, and exposes the declared
subrange type in the body.

An [`if` expression](../../language/control-flow/if-then-else.md#if-expressions)
accepts `elsif` branches and requires `else`. The compiler evaluates the first
true condition and its branch. Later conditions and branches stay unevaluated.
Every branch has one type. An `else if` starts a nested `if` expression and
requires its own `end if`.

`Result.IsOk()` tests the result tag without moving the payload. `Unwrap()`
moves an owned payload out of a temporary option or result and releases the
remaining container. `string.FromCodePoint` accepts `Code :=` and can be
passed as a callable. String membership uses the same `CONTAINS` instruction as other
collections.

## Parallel blocks

The bootstrap lowers [parallel blocks](../../language/concurrency/parallel.md) to
the native dependency graph. Each typed initializer becomes a function whose
inputs are the bindings it reads, including reads through nested closures.
Graph inputs snapshot immutable outer values. Forward references use node
results, and cycles produce a source diagnostic. The enclosing scope receives
the bindings after the scheduler completes the graph.

The shared IR verifier checks effects across calls and resource cleanup. The
bootstrap also supplies the results of its callable-origin analysis so that an
unresolved call is rejected even when a known closure has the same signature.

| File | Responsibility |
| --- | --- |
| [lowering/parallel.c](../../../../src/bootstrap/lowering/parallel.c) | Resolve graph inputs and dependencies, reject cycles, and emit a graph invocation. |
| [lowering/captures.c](../../../../src/bootstrap/lowering/captures.c) | Identify names that nested routines can capture. |
| [lowering/inputs.c](../../../../src/bootstrap/lowering/inputs.c) | Compact input registers for graph nodes and closures. |

## Reflection

With `Std.Reflection` loaded from the SDK, `.typeinfo` produces the standard
descriptors, including public members of concrete generic records. The
annotation checker assigns a site ID to each declaration with visible runtime
metadata. The bootstrap emits typed lookup routines and a catalog for free
routines, including source locations, callable signatures, and bound argument
wrappers. Source-retained annotations remain unavailable through runtime
lookups.

| File | Responsibility |
| --- | --- |
| [reflection/reflection.h](../../../../src/bootstrap/lowering/reflection/reflection.h) | Share helpers for reflection descriptors and metadata values. |
| [reflection/literals.c](../../../../src/bootstrap/lowering/reflection/literals.c) | Emit `.typeinfo` values and descriptors for public fields and methods. |
| [reflection/lookups.c](../../../../src/bootstrap/lowering/reflection/lookups.c) | Emit lookups for annotation values and callable routines, and build the routine catalog. |

## Pattern matching

Case statements and expressions share [coverage rules](../../language/pattern-matching/exhaustiveness.md).
Coverage of variants preserves the combinations of values across payload fields.
Only unguarded arms count toward exhaustiveness. Scalar ranges use inclusive
constant bounds and are checked for redundancy without enumerating wide integers.
Fieldless enum ranges follow declared backing ordinals. A matching arm runs its
guard once even when multiple labels in that arm match.

| File | Responsibility |
| --- | --- |
| [patterns/pattern.h](../../../../src/bootstrap/lowering/patterns/pattern.h) | Describe typed patterns, bindings, and coverage inputs. |
| [lowering/patterns/domain.c](../../../../src/bootstrap/lowering/patterns/domain.c) | Compare pattern bounds and compute scalar domains and successors. |
| [patterns/resolve.c](../../../../src/bootstrap/lowering/patterns/resolve.c) | Resolve variants and bindings and validate pattern types and shapes. |
| [patterns/coverage.c](../../../../src/bootstrap/lowering/patterns/coverage.c) | Check whether prior labels cover an interval or a combination of payload fields. |
| [patterns/emit.c](../../../../src/bootstrap/lowering/patterns/emit.c) | Emit pattern tests for case arms and nonbinding `is` expressions. |

## Analysis

| File | Responsibility |
| --- | --- |
| [analysis/analysis.h](../../../../src/bootstrap/analysis/analysis.h) | Declare analysis routines for program lowering and native output. |
| [analysis/flow.c](../../../../src/bootstrap/analysis/flow.c) | Check for reachable function exits without a return value. |
| [analysis/callable_origins.c](../../../../src/bootstrap/analysis/callable_origins.c) | Track callable values through registers, captures, and graph results. |
| [analysis/effects.c](../../../../src/bootstrap/analysis/effects.c) | Check contracts, parallel computations, and global initialization order through calls and cleanup. |
| [analysis/worker_math.c](../../../../src/bootstrap/analysis/worker_math.c) | Match worker-safe math imports by platform, library, symbol, and signature. |

The return analysis visits each reachable instruction once.
At a direct call, it waits until the callee can return.
The first reachable return lets the analysis continue after each waiting call.
A cycle without a return keeps those paths closed.

The compiler checks global initializers in declaration order.
It reports `FP3041` if an initializer can access its own binding or a later global.
The check follows calls, parallel nodes, and release routines.
Storing a routine in a binding does not call it.
Indirect calls use the callable signature without parameter labels.

## Output and storage

| File | Responsibility |
| --- | --- |
| [output/native.c](../../../../src/bootstrap/output/native.c) | Assemble and verify typed tables before native or C emission. |
| [output/runtime_driver.c](../../../../src/bootstrap/output/runtime_driver.c) | Compile the FPAS runtime and record its platform imports. |
| [output/runtime_source.c](../../../../src/bootstrap/output/runtime_source.c) | Validate runtime exports and emit C declarations and routine bodies. |
| [output/runtime_reachability.c](../../../../src/bootstrap/output/runtime_reachability.c) | Trace reachable instructions from exports and runtime bindings before emitting C. |
| [output/runtime_instructions.c](../../../../src/bootstrap/output/runtime_instructions.c) | Translate verified runtime instructions to C. |
| [output/runtime_internal.h](../../../../src/bootstrap/output/runtime_internal.h) | Share the output stream, program, and emission helpers between the two writers. |
| [output/runtime_source.h](../../../../src/bootstrap/output/runtime_source.h) | Declare the runtime source emitter. |
| [output/coff_archive.c](../../../../src/bootstrap/output/coff_archive.c) | Keep loadable COFF sections and symbols in the object bundle. |
| [storage/arena.c](../../../../src/bootstrap/storage/arena.c) | Allocate aligned storage in blocks and release it after compilation. |
| [storage/strings.c](../../../../src/bootstrap/storage/strings.c) | Intern strings and look up name spellings. |
| [storage/types.c](../../../../src/bootstrap/storage/types.c) | Register type descriptors and intern compound types and signatures. |
| [storage/program.c](../../../../src/bootstrap/storage/program.c) | Register functions and intern constants. |

The string index compares both length and bytes, including embedded zero bytes.
The constant index compares the type and all bits of the value.
The compiler assigns string, constant, and type IDs in insertion order.
The IR uses the same string and constant tables as the frontend.
Callable types can share a runtime layout and keep distinct parameter names for named arguments.

The runtime writer follows both branch targets, direct calls, and callback references.
After a direct call, the writer includes subsequent instructions only if the callee can return.
A replaceable runtime binding can return even if its default implementation cannot.
The [reachability test](../../../../tests/bootstrap/runtime_reachability.c) checks these rules, recursive calls, and unused routines.

The bootstrap compiler recognizes `Fs.IoError` and `fs.resolve_path` when
it compiles the shared [path unit](../../std/io/fs/path.md).

## Stage 1 link steps

The C code generator links Stage 1 only. Its link steps run in C. The
published compiler uses the FPAS [native backend](../compiler/native-backend.md).

| File | Responsibility |
| --- | --- |
| [codegen/work.h](../../../../src/bootstrap/codegen/work.h) | Define the buffers passed to the C linker routines. |
| [codegen/bootstrap_reachability.c](../../../../src/bootstrap/codegen/bootstrap_reachability.c) | Select reachable routines and execution flags. |
| [codegen/placement.c](../../../../src/bootstrap/codegen/placement.c) | Reserve image space between section layout and copy. |
| [codegen/bootstrap_placement.c](../../../../src/bootstrap/codegen/bootstrap_placement.c) | Assign section addresses and copy section data. |
| [codegen/x64/bootstrap_fixups.c](../../../../src/bootstrap/codegen/x64/bootstrap_fixups.c) | Resolve code targets and write their displacements. |
| [codegen/x64/memory.c](../../../../src/bootstrap/codegen/x64/memory.c) | Encode raw memory operations for x86-64. |
| [codegen/x64/elf_relocations.c](../../../../src/bootstrap/codegen/x64/elf_relocations.c) | Apply x86-64 ELF object relocations. |
| [codegen/elf/glibc_loader.c](../../../../src/bootstrap/codegen/elf/glibc_loader.c) | Write ELF dynamic symbols, relocations, and glibc loader entries. |
| [codegen/pe/bootstrap_relocations.c](../../../../src/bootstrap/codegen/pe/bootstrap_relocations.c) | Apply COFF object relocations and record absolute address sites. |
| [codegen/pe/bootstrap_imports.c](../../../../src/bootstrap/codegen/pe/bootstrap_imports.c) | Write PE32+ import descriptors, thunks, and names. |

The [object relocation test](../../../../tests/bootstrap/object_relocations.c) checks archive validation, import parsing, relocation arithmetic, jump stub bounds, and weak external selection.

## Tests

[Bootstrap generics tests](../../../../tests/bootstrap/genericstests.fpas) use
`fpas test` to run the C compiler directly. They run the shared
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

[Bootstrap statement tests](../../../../tests/bootstrap/statements.fpas) compare both compilers on
branch bodies, expression statements, operator precedence, and record fields.
They check when a recursive call lets execution reach the end of a function.

[Name tests](../../../../tests/bootstrap/names.fpas) check program names, unit qualifiers,
duplicate declarations, and access to private record members.

[Argument tests](../../../../tests/bootstrap/arguments.fpas) check argument order, callback
aliases, and method receivers. They reject overlapping exclusive borrows.

[Contract tests](../../../../tests/bootstrap/contracts.fpas) check indirect calls and result bindings.
They check that a `try` exit ends argument borrows before the postconditions run.

[Pure function tests](../../../../tests/bootstrap/purefunctions.fpas) check that the C bootstrap parses `pure function` declarations, methods, nested functions, and function types, and rejects invalid modifier combinations.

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
The bootstrap compiler parses C union declarations as opaque pointer targets.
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

The suites launch the C compiler through the [bootstrap test harness](../../../../tests/bootstrap/harness.fpas).
