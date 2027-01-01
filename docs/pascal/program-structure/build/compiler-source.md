# Compiler source

The self-hosted compiler reads FPAS source, checks semantics, and emits [Compiler IR](../compiler/compiler-ir.md).
The [FPASM source map](../compiler/fpasm.md#compiler-sources) follows typed kernels through parsing, semantic checks, SSA and x86-64 emission.
See [Compiler bootstrap](bootstrap.md) for build stages and verification commands.

## Entry points

Both stages use [the compiler project](../../../../src/fpas/compiler/fpas.fpasproj).

- [fpas.fpas](../../../../src/fpas/compiler/fpas.fpas) Declares public CLI commands and dispatches invocations.

## Compiler projects

- [compiler-source.fpasproj](../../../../src/fpas/compiler/compiler-source.fpasproj) Source text, scanner, tokens, diagnostics, wire encodings, and literal arithmetic.
- [compiler-numerics.fpasproj](../../../../src/fpas/compiler/compiler-numerics.fpasproj) Runtime entry signatures and the numeric encoders that the semantic checker and lowering share.
- [compiler-syntax.fpasproj](../../../../src/fpas/compiler/compiler-syntax.fpasproj) Parser and syntax tree behind `Compiler.Syntax.Parser`.
- [compiler-workspace.fpasproj](../../../../src/fpas/compiler/compiler-workspace.fpasproj) Project manifests, workspace loading, and the artifact cache.
- [compiler-semantic.fpasproj](../../../../src/fpas/compiler/compiler-semantic.fpasproj) Semantic checker, model, and unit-cache entry surface.
- [compiler-ssa.fpasproj](../../../../src/fpas/compiler/compiler-ssa.fpasproj) Typed SSA, optimization passes, and module verification. It references only `compiler-source`.
- [compiler-lowering.fpasproj](../../../../src/fpas/compiler/compiler-lowering.fpasproj) AST-to-SSA lowering, image builders, and IR-typed constant folding behind `Compiler.Lowering.Lower`.
- [compiler-backend.fpasproj](../../../../src/fpas/compiler/compiler-backend.fpasproj) Native x86-64 emitter and image writer behind `Executable`. It references only `compiler-source` and `compiler-ssa`.
- [compiler-analysis.fpasproj](../../../../src/fpas/compiler/compiler-analysis.fpasproj) Workspace analysis, unit-check cache, lint, and queries. It does not reference lowering or the backend.
- [compiler-output.fpasproj](../../../../src/fpas/compiler/compiler-output.fpasproj) Native output, incremental builds, and build session caches.
- [compiler-cli.fpasproj](../../../../src/fpas/compiler/compiler-cli.fpasproj) Provides [import graphs](../cli/affected-tests.md#source), progress, diagnostics, options, paging, and toolchain paths.
- [compiler-format.fpasproj](../../../../src/fpas/compiler/compiler-format.fpasproj) Source formatter behind `fpas fmt`.
- [compiler-run.fpasproj](../../../../src/fpas/compiler/compiler-run.fpasproj) Program runner, debugger, and profiler.
- [compiler-testing.fpasproj](../../../../src/fpas/compiler/compiler-testing.fpasproj) Test discovery, workers, and reports behind `fpas test`.
- [compiler-docs.fpasproj](../../../../src/fpas/compiler/compiler-docs.fpasproj) SDK declarations, guides, and diagnostic help behind `fpas doc`.
- [compiler-refactor.fpasproj](../../../../src/fpas/compiler/compiler-refactor.fpasproj) Source queries, completion, and rename refactoring.
- [fpas.fpasproj](../../../../src/fpas/compiler/fpas.fpasproj) Published compiler program and command driver.

## Analysis

`check`, `build`, semantic lint, and `refactor` share source resolution and semantic checking; native lowering receives checked units in dependency order. `doc` reads SDK exports and declarations from the same store.

- [analysis.fpas](../../../../src/fpas/compiler/compiler/analysis.fpas) Opens source snapshots, checks native targets, and collects diagnostics.

## CLI

The [SDK driver](sdk-driver.md) owns the checkout commands under `fpas sdk`.

CLI projects live under `compiler/cli/` and use the shared CLI project. The test runner also uses the debugger.

### Shared CLI support

[compiler-cli.fpasproj](../../../../src/fpas/compiler/compiler-cli.fpasproj) holds the progress, diagnostics, option, paging, and toolchain units that every command uses.

- [analysis.fpas](../../../../src/fpas/compiler/compiler/cli/shared/analysis.fpas) Uses the unit cache and rechecks edited source snapshots.
- [diagnostics.fpas](../../../../src/fpas/compiler/compiler/cli/shared/diagnostics.fpas) Renders compiler diagnostics and machine-applicable edits.
- [editplan.fpas](../../../../src/fpas/compiler/compiler/cli/shared/editplan.fpas) Builds byte edits and verifies them against captured source.
- [options.fpas](../../../../src/fpas/compiler/compiler/cli/shared/options.fpas) parses options. [usage.fpas](../../../../src/fpas/compiler/compiler/cli/shared/usage.fpas) suggests corrections.
- [outputpaths.fpas](../../../../src/fpas/compiler/compiler/cli/shared/outputpaths.fpas) Resolves absolute paths for CLI output.
- [paging.fpas](../../../../src/fpas/compiler/compiler/cli/shared/paging.fpas) Validates cursors and formats snapshot-bound list responses.
- [planformat.fpas](../../../../src/fpas/compiler/compiler/cli/shared/planformat.fpas) Encodes, diffs, and verifies unified edit and refactor plans.
- [progress.fpas](../../../../src/fpas/compiler/compiler/cli/shared/progress.fpas) Renders live progress on stderr.
- [queryreport.fpas](../../../../src/fpas/compiler/compiler/cli/shared/queryreport.fpas) Encodes source ranges, coverage, and declaration details for query reports.
- [toolchain.fpas](../../../../src/fpas/compiler/compiler/cli/shared/toolchain.fpas) Resolves SDK sources and the runtime cache for native analysis and `fpas env`.

### Command driver

[fpas.fpasproj](../../../../src/fpas/compiler/fpas.fpasproj) declares the commands and runs `build`, `check`, `lint`, `cache`, `init`, and check fixes.

- [build.fpas](../../../../src/fpas/compiler/compiler/cli/commands/build.fpas) Runs application and test builds from CLI arguments.
- [cache.fpas](../../../../src/fpas/compiler/compiler/cli/commands/cache.fpas) Resolves targets and runs `fpas cache show` and `fpas cache clear`.
- [cacheoutput.fpas](../../../../src/fpas/compiler/compiler/cli/commands/cacheoutput.fpas) Formats `fpas cache` reports as aligned text or bounded JSON.
- [checkfixes.fpas](../../../../src/fpas/compiler/compiler/cli/commands/checkfixes.fpas) Plans, checks, and applies compiler-suggested edits.
- [codec/spec.fpas](../../../../src/fpas/compiler/compiler/cli/commands/codec/spec.fpas) Declares `fpas codec json` arguments and options.
- [codec/validate.fpas](../../../../src/fpas/compiler/compiler/cli/commands/codec/validate.fpas) Validates selected record shapes and computes the transitive cache key.
- [codec/emit.fpas](../../../../src/fpas/compiler/compiler/cli/commands/codec/emit.fpas) Emits typed FPAS JSON encoder and decoder routines.
- [codec/command.fpas](../../../../src/fpas/compiler/compiler/cli/commands/codec/command.fpas) Runs validation, checks the output stamp, and writes generated units atomically.
- [commandline.fpas](../../../../src/fpas/compiler/compiler/cli/commands/commandline.fpas) Declares CLI commands with [browsing](../cli/browsing.md#source), [editing](../cli/editing.md#source), and [refactoring](../cli/transformations.md#source) options.
- [initproject.fpas](../../../../src/fpas/compiler/compiler/cli/commands/initproject.fpas) Creates console, library, test, desktop and terminal [starter projects](../cli/cli.md#creating-a-starter-project).
- [projectcheck/report.fpas](../../../../src/fpas/compiler/compiler/cli/commands/projectcheck/report.fpas) Collects diagnostics and reports each blocking dependency once per selected project.
- [projectcheck/receipt.fpas](../../../../src/fpas/compiler/compiler/cli/commands/projectcheck/receipt.fpas) Saves project check results and validates their inputs before reuse.
- [sourcecommands.fpas](../../../../src/fpas/compiler/compiler/cli/commands/sourcecommands.fpas) Declares source query and refactor commands.

### Formatter

[compiler-format.fpasproj](../../../../src/fpas/compiler/compiler-format.fpasproj) implements `fpas fmt` behind `Compiler.Cli.Format.Command`.

- [check.fpas](../../../../src/fpas/compiler/compiler/cli/format/check.fpas) Checks, previews, shows diffs, or applies source formatting.
- [imports.fpas](../../../../src/fpas/compiler/compiler/cli/format/imports.fpas) Orders uses aliases and moves attached comments with their clauses.
- [input.fpas](../../../../src/fpas/compiler/compiler/cli/format/input.fpas) Reads and formats standard input, including source fragments.
- [sources.fpas](../../../../src/fpas/compiler/compiler/cli/format/sources.fpas) Selects formatter inputs from files, directories, manifests, and patterns.
- [structure.fpas](../../../../src/fpas/compiler/compiler/cli/format/structure.fpas) Derives line breaks and indentation from the syntax tree.
- [text.fpas](../../../../src/fpas/compiler/compiler/cli/format/text.fpas) Reads tokens, comments, and target regions and checks that formatting preserves them.
- [variants.fpas](../../../../src/fpas/compiler/compiler/cli/format/variants.fpas) Merges formatting changes from the source selections for target directives.
- [wrap.fpas](../../../../src/fpas/compiler/compiler/cli/format/wrap.fpas) Wraps lists and binary expressions to the display width target.
- [writer.fpas](../../../../src/fpas/compiler/compiler/cli/format/writer.fpas) Writes formatted text and measures display columns.

### Run, debug, and profile

[compiler-run.fpasproj](../../../../src/fpas/compiler/compiler-run.fpasproj) implements `fpas run`, `fpas debug`, `fpas profile run`, `fpas profile self` and `fpas profile compare`.

- [debugevents.fpas](../../../../src/fpas/compiler/compiler/cli/run/debugevents.fpas) Displays debugger stops, source lines, frames, and locals.
- [debugger.fpas](../../../../src/fpas/compiler/compiler/cli/run/debugger.fpas) Compiles and supervises debug sessions and forwards JSON Lines events.
- [debugoptions.fpas](../../../../src/fpas/compiler/compiler/cli/run/debugoptions.fpas) Reads debugger commands and output settings for programs and tests.
- [launch.fpas](../../../../src/fpas/compiler/compiler/cli/run/launch.fpas) Builds a temporary executable and starts it with inherited streams and SDK library paths.
- [profile/difference.fpas](../../../../src/fpas/compiler/compiler/cli/run/profile/difference.fpas) Compares matching routines, source lines, and summary counters.
- [profile/findings.fpas](../../../../src/fpas/compiler/compiler/cli/run/profile/findings.fpas) Derives profiler findings from runtime measurements.
- [profile/model.fpas](../../../../src/fpas/compiler/compiler/cli/run/profile/model.fpas) Defines the report data and time formats.
- [profile/output.fpas](../../../../src/fpas/compiler/compiler/cli/run/profile/output.fpas) Formats profile reports as JSON, folded stacks, or aligned text.
- [profile/reader.fpas](../../../../src/fpas/compiler/compiler/cli/run/profile/reader.fpas) Reads raw measurements and saved profiles.
- [profile/runner.fpas](../../../../src/fpas/compiler/compiler/cli/run/profile/runner.fpas) Compiles programs and supervises profiled native executions.
- [profile/view.fpas](../../../../src/fpas/compiler/compiler/cli/run/profile/view.fpas) Filters and ranks routines and source lines.

### Test runner

[compiler-testing.fpasproj](../../../../src/fpas/compiler/compiler-testing.fpasproj) implements `fpas test`. It uses the debugger for `fpas test --debug`.

- [assertions.fpas](../../../../src/fpas/compiler/compiler/cli/test/assertions.fpas) Reads native assertion details and displays the call and operands.
- [cases.fpas](../../../../src/fpas/compiler/compiler/cli/test/cases.fpas) Discovers, filters, runs, and debugs test cases.
- [history.fpas](../../../../src/fpas/compiler/compiler/cli/test/history.fpas) Saves and loads the failing case identities for a project or workspace.
- [jobs.fpas](../../../../src/fpas/compiler/compiler/cli/test/jobs.fpas) Reads the logical CPU count and resolves automatic or explicit test worker counts.
- [output.fpas](../../../../src/fpas/compiler/compiler/cli/test/output.fpas) Writes test catalogs and run summaries.
- [progress.fpas](../../../../src/fpas/compiler/compiler/cli/test/progress.fpas) Displays active workers and reports completed tests.
- [report.fpas](../../../../src/fpas/compiler/compiler/cli/test/report.fpas) Decodes catalogs and emits case and suite reports.
- [restore.fpas](../../../../src/fpas/compiler/compiler/cli/test/restore.fpas) Restores saved test executables and reports invalid inputs.
- [runner.fpas](../../../../src/fpas/compiler/compiler/cli/test/runner.fpas) Builds or restores test projects, lists cases, and reports results.
- [workers.fpas](../../../../src/fpas/compiler/compiler/cli/test/workers.fpas) Schedules isolated test processes with bounded tasks and collects their results in memory.

### SDK documentation

[SDK guides, lookup and search](../cli/api-lookup.md) maps the documentation commands to their source files.
See [diagnostic help](../cli/diagnostics.md#explain-a-diagnostic) for the error catalog.

- [catalog.fpas](../../../../src/fpas/compiler/compiler/cli/docs/catalog.fpas) Reads the public declarations and comments of SDK and built-in units.
- [output.fpas](../../../../src/fpas/compiler/compiler/cli/docs/output.fpas) Renders `fpas doc` results as text or JSON and sets the exit status.

### Queries and refactoring

[compiler-refactor.fpasproj](../../../../src/fpas/compiler/compiler-refactor.fpasproj) implements `fpas query`, completion, and `fpas refactor`.

- [plan.fpas](../../../../src/fpas/compiler/compiler/cli/refactor/plan.fpas) Records rename requests, file revisions, and edits.
- [publish.fpas](../../../../src/fpas/compiler/compiler/cli/shared/publish.fpas) Publishes checked edits to source files.
- [query.fpas](../../../../src/fpas/compiler/compiler/cli/refactor/query.fpas) Analyzes a source context and reports available query results.
- [queryfields.fpas](../../../../src/fpas/compiler/compiler/cli/refactor/queryfields.fpas) Formats call, owner, and definition fields of query reports.
- [rename.fpas](../../../../src/fpas/compiler/compiler/cli/refactor/rename.fpas) Previews and applies a checked symbol rename.
- [renameoutput.fpas](../../../../src/fpas/compiler/compiler/cli/refactor/renameoutput.fpas) Prints rename plans and publication results.
- [targets.fpas](../../../../src/fpas/compiler/compiler/cli/refactor/targets.fpas) Validates `--symbol` and position selectors for queries and renames.

## Image

- [assembler.fpas](../../../../src/fpas/compiler/compiler/image/assembler.fpas) Assembles the in-memory `Compiler.Ssa.Program.Module` with the owner identifier supplied by lowering.
- [imports.fpas](../../../../src/fpas/compiler/compiler/image/foreign/imports.fpas) Registers C libraries and imported symbols.
- [constants.fpas](../../../../src/fpas/compiler/compiler/image/constants.fpas) Builds string and constant tables in entry order and decodes constant payloads.
- [debugbindings.fpas](../../../../src/fpas/compiler/compiler/image/debugbindings.fpas) Tracks named registers and their visible instruction ranges.
- [encoding.fpas](../../../../src/fpas/compiler/compiler/metadata/encoding.fpas) Defines frontend lowering operations, descriptors, and metadata IDs.
- [globals.fpas](../../../../src/fpas/compiler/compiler/image/globals.fpas) Reserves global slots and tracks their initializer and callable target.
- [graphs.fpas](../../../../src/fpas/compiler/compiler/image/graphs.fpas) Registers execution graphs and their nodes.
- [hostimports.fpas](../../../../src/fpas/compiler/compiler/image/hostimports.fpas) Registers host imports, signatures, and effects.
- [processabi.fpas](../../../../src/fpas/compiler/compiler/image/processabi.fpas) Defines the host ABI used by process intrinsics.
- [routines.fpas](../../../../src/fpas/compiler/compiler/image/routines.fpas) Tracks routine builders and finalizes each routine directly into constructed SSA.
- [compound.fpas](../../../../src/fpas/compiler/compiler/image/routines/compound.fpas) Builds register windows, copies, constants, comparisons, and jump patches from the routine primitives.
- [archive.fpas](../../../../src/fpas/compiler/compiler/image/routines/archive.fpas) Converts finalized routines into `Program.Routine` entries and interns source paths in the same pass.
- [entries.fpas](../../../../src/fpas/compiler/compiler/image/routines/entries.fpas) Binds runtime entry points to runtime routines.
- [runtimeentries.fpas](../../../../src/fpas/compiler/compiler/metadata/runtimeentries.fpas) Lists the runtime entries and their import signatures.
- [ssalower.fpas](../../../../src/fpas/compiler/compiler/image/ssalower.fpas) Records source transitions, resolves frame slots, and constructs block-parameter SSA.
- [ssablocks.fpas](../../../../src/fpas/compiler/compiler/image/ssablocks.fpas) Closes blocks at labels and terminators, resolves edges and literal updates, and numbers reachable blocks.
- [ssalowerops.fpas](../../../../src/fpas/compiler/compiler/image/ssalowerops.fpas) Builds SSA operations and records which values need frame slots.
- [types.fpas](../../../../src/fpas/compiler/compiler/image/types.fpas) Interns structural types and callable signatures by their fields. The [image type tests](../../../../tests/fpas/compiler/unit/imagetypes.fpas) check parameter modes, variadic calls, descriptor growth and reset.
- [typetable.fpas](../../../../src/fpas/compiler/compiler/image/typetable.fpas) Reserves descriptor IDs and resolves properties across recursive data layouts.

## Lowering

- [datatypes.fpas](../../../../src/fpas/compiler/compiler/lowering/declarations/datatypes.fpas) Registers named layouts before lowering signatures, fields or payloads.

The [lowering context](../../../../src/fpas/compiler/compiler/lowering/targets/context.fpas) takes ownership of the checked workspace and maps types and symbols to image layouts, registers, and routine slots. The [unit pass](../../../../src/fpas/compiler/compiler/lowering/declarations/units.fpas) retains checked bodies for deferred routines and generic templates while other units keep identities, imports, exports, case-label initializers, and C declarations. Lowering emits deferred bodies and generic instances on demand.
The semantic driver checks return paths, effects, pattern coverage, and generic instances. `CheckedTarget.Accept` rejects diagnostics and incomplete bodies before lowering. Use `Origin` for broken lowering invariants (`FP9001`); keep language diagnostics in analysis.

### Entry points and declarations

- [ctypes.fpas](../../../../src/fpas/compiler/compiler/lowering/declarations/ctypes.fpas) Lowers C-compatible declarations and their layout annotations.
- [deferred.fpas](../../../../src/fpas/compiler/compiler/lowering/deferred.fpas) Records deferred routine bodies and lowers them on demand.
- [prebuilt.fpas](../../../../src/fpas/compiler/compiler/lowering/deferred/prebuilt.fpas) Matches deferred and generic routines against cached unit objects and resolves their symbolic dependencies before lowering.
- [captures.fpas](../../../../src/fpas/compiler/compiler/lowering/declarations/captures.fpas) Maps checked closure environments to the enclosing frame's registers.
- [context.fpas](../../../../src/fpas/compiler/compiler/lowering/targets/context.fpas) Holds the checked workspace for one native target.
- [literals.fpas](../../../../src/fpas/compiler/compiler/lowering/targets/literals.fpas) Decodes text and numeric literals from the active source document.
- [lower.fpas](../../../../src/fpas/compiler/compiler/lowering/lower.fpas) Emits a checked program or test suite. Development, release, debugger and standard library builds use the same path for declarations and deferred routines.
- [types.fpas](../../../../src/fpas/compiler/compiler/lowering/types.fpas) Maps checked semantic type IDs to image layouts.
- [units.fpas](../../../../src/fpas/compiler/compiler/lowering/declarations/units.fpas) Installs resolved imports and emits units in dependency order.
- [declarations.fpas](../../../../src/fpas/compiler/compiler/lowering/declarations.fpas) Reserves image slots, registers layouts, and emits declaration bodies.
- [expressions.fpas](../../../../src/fpas/compiler/compiler/lowering/expressions.fpas) Emits operators and expression chains from the syntax tree.
- [foreign.fpas](../../../../src/fpas/compiler/compiler/lowering/declarations/foreign.fpas) Emits C library declarations and external routine wrappers.
- [callbacks.fpas](../../../../src/fpas/compiler/compiler/lowering/expressions/intrinsics/foreign/callbacks.fpas) Emits adapters that convert C arguments and results for named FPAS routines.
- [modifiers.fpas](../../../../src/fpas/compiler/compiler/lowering/declarations/modifiers.fpas) Verifies visibility and method modifiers for image declarations.
- [patterns.fpas](../../../../src/fpas/compiler/compiler/lowering/patterns.fpas) Emits case arms in syntax order and lowers pattern tests.
- [records.fpas](../../../../src/fpas/compiler/compiler/lowering/declarations/records.fpas) Registers record layouts, method signatures, and field initializer slots.
- [routines.fpas](../../../../src/fpas/compiler/compiler/lowering/declarations/routines.fpas) Emits routine bodies, contracts, and closure construction.
- [statements.fpas](../../../../src/fpas/compiler/compiler/lowering/statements.fpas) Emits statements and control flow in syntax child order.
- [specializations.fpas](../../../../src/fpas/compiler/compiler/lowering/specializations.fpas) Emits concrete specializations and resolves the record layout used by each static method.
- [variants.fpas](../../../../src/fpas/compiler/compiler/lowering/declarations/variants.fpas) Emits enum and error layouts from variant syntax.

### Expressions

- [aggregates.fpas](../../../../src/fpas/compiler/compiler/lowering/expressions/aggregates.fpas) Compiles record construction and aggregate updates.
- [arguments.fpas](../../../../src/fpas/compiler/compiler/lowering/expressions/calls/arguments.fpas) Checks argument types, names, passing modes, and evaluation.
- [arrayfactories.fpas](../../../../src/fpas/compiler/compiler/lowering/expressions/intrinsics/arrayfactories.fpas) Compiles the native array construction helpers.
- [arrays.fpas](../../../../src/fpas/compiler/compiler/lowering/expressions/arrays.fpas) Emits array construction and other array operations.
- [bits.fpas](../../../../src/fpas/compiler/compiler/lowering/expressions/bits.fpas) Lowers integer bit and slice reads and writes.
- [branches.fpas](../../../../src/fpas/compiler/compiler/lowering/expressions/branches.fpas) Compiles conditional and case expressions.
- [calls.fpas](../../../../src/fpas/compiler/compiler/lowering/expressions/calls.fpas) Emits calls to declared routines and their generic instances with the resolved signatures.
- [foreign/calls.fpas](../../../../src/fpas/compiler/compiler/lowering/expressions/intrinsics/foreign/calls.fpas) Tracks C libraries, resolves bindings in their declaring unit, and emits C calls.
- [collectionintrinsics.fpas](../../../../src/fpas/compiler/compiler/lowering/expressions/intrinsics/collectionintrinsics.fpas) Checks and emits SDK array and dictionary operations.
- [fileintrinsics.fpas](../../../../src/fpas/compiler/compiler/lowering/expressions/intrinsics/fileintrinsics.fpas) Compiles filesystem, digest and byte-slice operations.
- [genericcalls.fpas](../../../../src/fpas/compiler/compiler/lowering/expressions/calls/genericcalls.fpas) Maps checked call substitutions to concrete routine instances.
- [hostcalls.fpas](../../../../src/fpas/compiler/compiler/lowering/expressions/intrinsics/hostcalls.fpas) Marshals typed intrinsic arguments and emits host calls.
- [intrinsics.fpas](../../../../src/fpas/compiler/compiler/lowering/expressions/intrinsics.fpas) Compiles built-in operations and intrinsic calls.
- [socketintrinsics.fpas](../../../../src/fpas/compiler/compiler/lowering/expressions/intrinsics/socketintrinsics.fpas) Lowers TCP, UDP and TLS calls with resource borrow modes.
- [invocation.fpas](../../../../src/fpas/compiler/compiler/lowering/expressions/calls/invocation.fpas) Compiles callable invocations and call arguments.
- [layoutintrinsics.fpas](../../../../src/fpas/compiler/compiler/lowering/expressions/intrinsics/layoutintrinsics.fpas) Compiles shared frame and object layout constants.
- [members.fpas](../../../../src/fpas/compiler/compiler/lowering/expressions/members.fpas) Resolves member access and method calls.
- [memoryintrinsics.fpas](../../../../src/fpas/compiler/compiler/lowering/expressions/intrinsics/memoryintrinsics.fpas) Compiles raw memory operations and runtime callback addresses.
- [memoryservices.fpas](../../../../src/fpas/compiler/compiler/lowering/expressions/intrinsics/memoryservices.fpas) Lowers runtime services and records literal operation IDs.
- [names.fpas](../../../../src/fpas/compiler/compiler/lowering/expressions/names.fpas) Resolves source identifiers, including qualified names.
- [pipeintrinsics.fpas](../../../../src/fpas/compiler/compiler/lowering/expressions/intrinsics/pipeintrinsics.fpas) Compiles standalone local-pipe intrinsics.
- [places.fpas](../../../../src/fpas/compiler/compiler/lowering/expressions/places.fpas) Emits reads, writes, and borrows for the checked places.
- [processintrinsics.fpas](../../../../src/fpas/compiler/compiler/lowering/expressions/intrinsics/processintrinsics.fpas) Compiles native process operations.
- [reflection.fpas](../../../../src/fpas/compiler/compiler/lowering/expressions/reflection.fpas) Emits annotation and reflection metadata.
- [taskintrinsics.fpas](../../../../src/fpas/compiler/compiler/lowering/expressions/intrinsics/taskintrinsics.fpas) Checks and emits the task scope and mailbox operations of `Std.Execution.Native`.
- [weakintrinsics.fpas](../../../../src/fpas/compiler/compiler/lowering/expressions/intrinsics/weakintrinsics.fpas) Checks and emits the weak reference operations of `Std.Memory.Native`.
- [variants.fpas](../../../../src/fpas/compiler/compiler/lowering/expressions/variants.fpas) Compiles variant constructors and payloads.

### Patterns

- [tests.fpas](../../../../src/fpas/compiler/compiler/lowering/patterns/tests.fpas) Describes the tests to emit for checked patterns.
- [scalars.fpas](../../../../src/fpas/compiler/compiler/lowering/patterns/scalars.fpas) Emits scalar comparisons for checked labels.
- [variants.fpas](../../../../src/fpas/compiler/compiler/lowering/patterns/variants.fpas) Emits variant and payload tests.

### Reflection

- [annotations.fpas](../../../../src/fpas/compiler/compiler/lowering/reflection/annotations.fpas) Registers annotation declarations, sites, and applications for reflection.
- [arguments.fpas](../../../../src/fpas/compiler/compiler/lowering/reflection/arguments.fpas) Reads annotation arguments, policy markers, and target lists into encoded applications.

### Statements

- [bindings.fpas](../../../../src/fpas/compiler/compiler/lowering/statements/bindings.fpas) Compiles local declarations, assignments, and scoped owners.
- [loops.fpas](../../../../src/fpas/compiler/compiler/lowering/statements/loops.fpas) Compiles loop control and iteration.
- [parallelblocks.fpas](../../../../src/fpas/compiler/compiler/lowering/statements/parallelblocks.fpas) Compiles dependency graphs for parallel blocks.

### Symbol layouts

- [generics.fpas](../../../../src/fpas/compiler/compiler/lowering/symbols/generics.fpas) Tracks generic declarations, type bindings, and the context needed to specialize templates.
- [processtypes.fpas](../../../../src/fpas/compiler/compiler/lowering/symbols/processtypes.fpas) Registers the process event record and its visible fields when a `Native.Next` call resolves.
- [routines.fpas](../../../../src/fpas/compiler/compiler/lowering/symbols/routines.fpas) Tracks concrete routine signatures, captures, and declaration sites.
- [scope.fpas](../../../../src/fpas/compiler/compiler/lowering/symbols/scope.fpas) Indexes local bindings by stack slot. Each nested frame starts at the end of the enclosing frame. Closing a block restores the prior slot of each name. Nested routines stay visible until the enclosing frame ends.
- [bindings.fpas](../../../../src/fpas/compiler/compiler/lowering/symbols/scope/bindings.fpas) Declares and resolves lexical bindings.
- [templates.fpas](../../../../src/fpas/compiler/compiler/lowering/symbols/templates.fpas) Registers checked type parameters and routine templates for specialization.
- [types.fpas](../../../../src/fpas/compiler/compiler/lowering/symbols/types.fpas) Tracks source type declarations, aliases, and constraints.
- [typerules.fpas](../../../../src/fpas/compiler/compiler/lowering/symbols/typerules.fpas) Identifies numeric layouts and binds checked specialization arguments.
- [typesyntax.fpas](../../../../src/fpas/compiler/compiler/lowering/symbols/typesyntax.fpas) Maps checked type expressions and declaration signatures to image layouts.
- [units.fpas](../../../../src/fpas/compiler/compiler/lowering/symbols/units.fpas) Tracks unit context, aliases, visible names, and loading status.

### Expression state

- [contracts.fpas](../../../../src/fpas/compiler/compiler/lowering/expressions/values/contracts.fpas) Tracks routine contracts and emits contract checks.
- [operators.fpas](../../../../src/fpas/compiler/compiler/lowering/expressions/values/operators.fpas) Emits operations on checked values.
- [ownership.fpas](../../../../src/fpas/compiler/compiler/lowering/expressions/values/ownership.fpas) Tracks borrows and temporary owners. It emits releases before a return or a postcondition check.
- [propagation.fpas](../../../../src/fpas/compiler/compiler/lowering/expressions/values/propagation.fpas) Compiles early propagation of option and result failures.
- [state.fpas](../../../../src/fpas/compiler/compiler/lowering/expressions/values/state.fpas) Tracks expression results and saves and restores the state of routine frames.
- [payload.fpas](../../../../src/fpas/compiler/compiler/lowering/expressions/values/state/payload.fpas) Loads bindings and emits calls, closures, returns, and captured elements.

### Pattern tests

- [Pattern layout tests](../../../../tests/fpas/compiler/unit/patterns.fpas) Check ordinal ordering and case coverage.

## Numerics

`compiler-source` owns the arithmetic over literal digits and magnitudes.
`compiler-semantic` uses both operands of a binary expression to resolve literal types.
`compiler-lowering` uses `compiler-numerics` to encode each numeric literal directly in its checked layout.

### Literal arithmetic

- [digits.fpas](../../../../src/fpas/compiler/compiler/source/numerics/digits.fpas) Parses numeric digit sequences.
- [limbs.fpas](../../../../src/fpas/compiler/compiler/source/numerics/limbs.fpas) Implements arithmetic over integer limbs.
- [literal.fpas](../../../../src/fpas/compiler/compiler/source/numerics/literal.fpas) Resolves numeric literal tokens and types.
- [magnitudes.fpas](../../../../src/fpas/compiler/compiler/source/numerics/magnitudes.fpas) Manipulates unsigned magnitudes for literal evaluation.

### Constant folding

- [binaryfloat.fpas](../../../../src/fpas/compiler/compiler/numerics/binaryfloat.fpas) Encodes binary floating-point literals.
- [numerics.fpas](../../../../src/fpas/compiler/compiler/image/numerics.fpas) Builds typed numeric constants.
- [decimal.fpas](../../../../src/fpas/compiler/compiler/numerics/decimal.fpas) Encodes decimal literals.
- [integer.fpas](../../../../src/fpas/compiler/compiler/numerics/integer.fpas) Checks and encodes integer literals.

## Output

- [buildevents.fpas](../../../../src/fpas/compiler/compiler/output/buildevents.fpas) Defines the build phases reported to the caller.
- [incremental.fpas](../../../../src/fpas/compiler/compiler/output/incremental.fpas) Prepares and publishes verified executables and reports build activity through a callback.
- [native.fpas](../../../../src/fpas/compiler/compiler/output/native.fpas) Selects the entry point and build mode for each native target, calls the [native backend](../compiler/native-backend.md), and reports output errors.
- [commands.fpas](../../../../src/fpas/compiler/compiler/output/commands.fpas) Dispatches checks and prepares and publishes project targets.
- [stdarchive.fpas](../../../../src/fpas/compiler/compiler/output/stdarchive.fpas) Builds the prebuilt standard-library [unit object archive](unit-objects.md).
- [stdlib.fpas](../../../../src/fpas/compiler/compiler/output/stdlib.fpas) Builds the unified [`std.fplib` archive](unit-format.md) directly from source.

### Build caches

Native build records include the selected runtime entry, target compiler fingerprint, and observed runtime units. Build caches store entries in the [artifact cache](#artifact-cache).

- [objects.fpas](../../../../src/fpas/compiler/compiler/output/cache/objects.fpas) Loads and saves relocatable [unit objects](unit-objects.md) for live units in development builds.
- [session.fpas](../../../../src/fpas/compiler/compiler/output/cache/session.fpas) Stores and restores native executables for the debugger and profiler.
- [testbuild.fpas](../../../../src/fpas/compiler/compiler/output/cache/testbuild.fpas) Saves test builds and validates cache inputs.

### WebAssembly backend

The [WebAssembly backend](../compiler/wasm.md) emits freestanding modules, [WASI commands](../compiler/wasi.md) and [browser programs](../compiler/web.md) directly from verified SSA.

### C11 backend

The [snapshot generator](snapshot.md#generator) emits the compiler and its runtime as C11 from typed SSA.

### Native backend

The [native backend](../compiler/native-backend.md) in `compiler/backend/` lowers verified IR to x86-64 PE32+ or ELF executables.

## Project

- [build.fpas](../../../../src/fpas/compiler/compiler/project/build.fpas) Plans executable entry points and checks output collisions.
- [document.fpas](../../../../src/fpas/compiler/compiler/project/document.fpas) Defines the JSON fields of a manifest and decodes them.
- [manifest.fpas](../../../../src/fpas/compiler/compiler/project/manifest.fpas) Decodes and validates project and workspace manifests.

## Semantic model

- [interop.fpas](../../../../src/fpas/compiler/compiler/semantic/interop.fpas) Resolves C-compatible types and identifies C layout annotations.
- [types/cpointers.fpas](../../../../src/fpas/compiler/compiler/semantic/types/cpointers.fpas) Checks C pointer targets and callback signatures before and after type substitution.
- [interop/validation.fpas](../../../../src/fpas/compiler/compiler/semantic/interop/validation.fpas) Validates C layout annotations and members.
- [recursivetypes.fpas](../../../../src/fpas/compiler/compiler/semantic/types/recursivetypes.fpas) Checks finite values and generic expansion in recursive declarations.
- [calls/binding.fpas](../../../../src/fpas/compiler/compiler/semantic/expressions/calls/binding.fpas) Binds call arguments and supplies contextual types for nested constructors.
- [calls/borrows.fpas](../../../../src/fpas/compiler/compiler/semantic/expressions/calls/borrows.fpas) Rejects arguments that read the root binding of a `var` argument.
- [calls/construction.fpas](../../../../src/fpas/compiler/compiler/semantic/expressions/calls/construction.fpas) Checks record, variant, and array factory construction.
- [calls/intrinsics.fpas](../../../../src/fpas/compiler/compiler/semantic/expressions/calls/intrinsics.fpas) Checks the arguments and results of intrinsic calls.
- [expressions/constructors.fpas](../../../../src/fpas/compiler/compiler/semantic/expressions/constructors.fpas) Types constructors and array factories that code uses as callable values.
- [expressions/settle.fpas](../../../../src/fpas/compiler/compiler/semantic/expressions/settle.fpas) Gives open literals and constructors their final type.
- [places.fpas](../../../../src/fpas/compiler/compiler/semantic/places.fpas) Checks writable places and records their steps for lowering.

The semantic driver reads syntax trees from the workspace store, assigns stable IDs, registers names, and resolves signatures before checking bodies. The model stores types and symbols in pages; each unit retains its interface, expression types, references, and diagnostics.

- [captures.fpas](../../../../src/fpas/compiler/compiler/semantic/flow/captures.fpas) Resolves closure environments from checked references.
- [driver.fpas](../../../../src/fpas/compiler/compiler/semantic/driver.fpas) Checks interfaces and bodies in dependency order. Registration and checking update one workspace model. The cache reader keeps serialized unit data separately.
- [sources.fpas](../../../../src/fpas/compiler/compiler/semantic/driver/sources.fpas) selects roots and imports. [capabilities.fpas](../../../../src/fpas/compiler/compiler/semantic/driver/capabilities.fpas) checks host requirements through fresh and cached references.
- [execution.fpas](../../../../src/fpas/compiler/compiler/semantic/driver/execution.fpas) records which units need startup code or parallel execution. Lowering and the object cache use these decisions.
- [exports.fpas](../../../../src/fpas/compiler/compiler/semantic/driver/exports.fpas) checks explicit library export names, visibility and signatures.
- [model.fpas](../../../../src/fpas/compiler/compiler/semantic/model.fpas) Shares empty collections across symbols and expressions. Changes to a copy leave the original snapshot intact. `ExpressionAt` sees pending writes to the active page. Call `FlushBuffers` before reading the entire table.
- [types.fpas](../../../../src/fpas/compiler/compiler/semantic/types.fpas) Interns types and checks compatibility. The table compares complete type shapes, including callable labels. It caches scalar IDs on first use. Never carry IDs across workspace analyses.
- [interfaces.fpas](../../../../src/fpas/compiler/compiler/semantic/declarations/interfaces.fpas) Registers declarations and resolves uses aliases.
- [shapes.fpas](../../../../src/fpas/compiler/compiler/semantic/types/shapes.fpas) Checks the structure of records, enums, errors, and annotations.
- [signatures.fpas](../../../../src/fpas/compiler/compiler/semantic/types/signatures.fpas) Resolves declared types and callable signatures. It uses one table per unit to track completed declarations and detects cycles in type aliases.
- [spelling.fpas](../../../../src/fpas/compiler/compiler/semantic/types/spelling.fpas) Formats checked types with local import names.
- [typecheck.fpas](../../../../src/fpas/compiler/compiler/semantic/types/typecheck.fpas) Validates type expressions, generic constraints, ownership rules, and declaration modifiers.
- [signatures/ordinals.fpas](../../../../src/fpas/compiler/compiler/semantic/types/signatures/ordinals.fpas) Resolves enum values and subrange bounds.
- [constants.fpas](../../../../src/fpas/compiler/compiler/semantic/types/constants.fpas) Evaluates scoped integer constants and expressions, checks width and range, and compares case intervals through 128 bits.
- [scopes.fpas](../../../../src/fpas/compiler/compiler/semantic/scopes.fpas) tracks lexical names and references. [namehints.fpas](../../../../src/fpas/compiler/compiler/semantic/namehints.fpas) suggests visible names.
- [annotations.fpas](../../../../src/fpas/compiler/compiler/semantic/declarations/annotations.fpas) Validates annotation applications and element values against declarations.
- [policies.fpas](../../../../src/fpas/compiler/compiler/semantic/declarations/annotations/policies.fpas) Reads the Std.Reflection policy markers of annotation types.
- [runtime.fpas](../../../../src/fpas/compiler/compiler/semantic/types/runtime.fpas) Checks Runtime.Routine declarations and identifies runtime routines and imports.
- [builtins.fpas](../../../../src/fpas/compiler/compiler/semantic/types/builtins.fpas) Describes scalar types, intrinsic source units, and host signatures used for argument and return types.
- [builtins/values.fpas](../../../../src/fpas/compiler/compiler/semantic/types/builtins/values.fpas) Describes the fields, variants, and constants of intrinsic units.
- [members.fpas](../../../../src/fpas/compiler/compiler/semantic/expressions/members.fpas) Resolves names and member access.
- [members/intrinsics.fpas](../../../../src/fpas/compiler/compiler/semantic/expressions/members/intrinsics.fpas) Resolves intrinsic members of built-in types.
- [generics.fpas](../../../../src/fpas/compiler/compiler/semantic/types/generics.fpas) Infers and substitutes type arguments.
- [constraints.fpas](../../../../src/fpas/compiler/compiler/semantic/types/constraints.fpas) Checks user-defined constraints, record `is` clauses, and calls through a constraint.
- [expressions.fpas](../../../../src/fpas/compiler/compiler/semantic/expressions.fpas) dispatches expression checks. [ownedresults.fpas](../../../../src/fpas/compiler/compiler/semantic/expressions/ownedresults.fpas) marks transfers of fresh success values and field reads in postconditions.
- [expressions/visitor.fpas](../../../../src/fpas/compiler/compiler/semantic/expressions/visitor.fpas) Passes the nested expression check to the expression units.
- [expressions/literals.fpas](../../../../src/fpas/compiler/compiler/semantic/expressions/literals.fpas) Types literals from their text and the expected type.
- [expressions/calls.fpas](../../../../src/fpas/compiler/compiler/semantic/expressions/calls.fpas) Checks call arguments, annotation bindings, and runtime memory intrinsics.
- [expressions/operators.fpas](../../../../src/fpas/compiler/compiler/semantic/expressions/operators.fpas) Checks unary and binary operators, `is`, and `try`.
- [expressions/collections.fpas](../../../../src/fpas/compiler/compiler/semantic/expressions/collections.fpas) Checks index, slice, and bit selections and array and dictionary literals.
- [operators.fpas](../../../../src/fpas/compiler/compiler/semantic/types/operators.fpas) Checks the types of binary operands.
- [arguments.fpas](../../../../src/fpas/compiler/compiler/semantic/expressions/calls/arguments.fpas) Checks call arguments and result types.
- [calls/diagnostics.fpas](../../../../src/fpas/compiler/compiler/semantic/expressions/calls/diagnostics.fpas) Builds structured argument diagnostics.
- [statements.fpas](../../../../src/fpas/compiler/compiler/semantic/statements.fpas) Checks blocks, declarations, and contracts.
- [statements/values.fpas](../../../../src/fpas/compiler/compiler/semantic/statements/values.fpas) Checks assignments and returns. Supplies types for local binding diagnostics.
- [statements/iteration.fpas](../../../../src/fpas/compiler/compiler/semantic/statements/iteration.fpas) Checks the item type and implicit calls in loops over `Iterable` values.
- [statements/contracts.fpas](../../../../src/fpas/compiler/compiler/semantic/statements/contracts.fpas) Declares the result name of a contract clause.
- [returns.fpas](../../../../src/fpas/compiler/compiler/semantic/flow/returns.fpas) Checks reachable returns and fallthrough.
- [patterns.fpas](../../../../src/fpas/compiler/compiler/semantic/expressions/patterns.fpas) Resolves case bindings and validates case coverage.
- [patterns/coverage.fpas](../../../../src/fpas/compiler/compiler/semantic/expressions/patterns/coverage.fpas) Checks coverage across combinations of variant payloads.
- [patterns/heads.fpas](../../../../src/fpas/compiler/compiler/semantic/expressions/patterns/heads.fpas) Resolves the constructors of option, result, and enum labels.
- [patterns/labels.fpas](../../../../src/fpas/compiler/compiler/semantic/expressions/patterns/labels.fpas) Checks case labels and records their types.
- [patterns/spans.fpas](../../../../src/fpas/compiler/compiler/semantic/expressions/patterns/spans.fpas) Compares the bounds of scalar labels.
- [patterns/values.fpas](../../../../src/fpas/compiler/compiler/semantic/expressions/patterns/values.fpas) Evaluates constant labels for the checker and for lowering.
- [ownership.fpas](../../../../src/fpas/compiler/compiler/semantic/types/ownership.fpas) Tracks storage roots through field and index projections and checks exclusive borrows.
- [effects.fpas](../../../../src/fpas/compiler/compiler/semantic/flow/effects.fpas) Records the host effects, global accesses, and calls of each routine.
- [effects/graphs.fpas](../../../../src/fpas/compiler/compiler/semantic/flow/effects/graphs.fpas) Propagates effect masks along the call graph.
- [effects/bindings.fpas](../../../../src/fpas/compiler/compiler/semantic/flow/effects/bindings.fpas) Checks dependency cycles and effects in parallel bindings.
- [effects/callables.fpas](../../../../src/fpas/compiler/compiler/semantic/flow/effects/callables.fpas) Resolves callable aliases and matches call targets by signature.
- [effects/checks.fpas](../../../../src/fpas/compiler/compiler/semantic/flow/effects/checks.fpas) Checks contract calls and parallel generators.
- [effects/summaries.fpas](../../../../src/fpas/compiler/compiler/semantic/flow/effects/summaries.fpas) Writes the effect summaries of checked units.
- [effects/initialization.fpas](../../../../src/fpas/compiler/compiler/semantic/flow/effects/initialization.fpas) Checks dependencies of global initializers.
- [effects/sites.fpas](../../../../src/fpas/compiler/compiler/semantic/flow/effects/sites.fpas) Collects the explicit and implicit calls in routine bodies.
- [effects/implied.fpas](../../../../src/fpas/compiler/compiler/semantic/flow/effects/implied.fpas) Resolves implicit calls for each instance of a generic routine.
- [effects/propagation.fpas](../../../../src/fpas/compiler/compiler/semantic/flow/effects/propagation.fpas) Collects the direct effects and the call graph.
- [effects/conditional.fpas](../../../../src/fpas/compiler/compiler/semantic/flow/effects/conditional.fpas) Checks generic callback requirements against the arguments of each call.
- [effects/purity.fpas](../../../../src/fpas/compiler/compiler/semantic/flow/effects/purity.fpas) Verifies `pure function` declarations, closures, generic instantiations, value domain, and shortest call paths.
- [rules.fpas](../../../../src/fpas/compiler/compiler/semantic/rules.fpas) Applies the value rules below to checked bodies and generic instances. Only `None`, empty collections and calls need checks for missing type context.
- [rules/entries.fpas](../../../../src/fpas/compiler/compiler/semantic/rules/entries.fpas) Checks bindings to runtime entries.
- [rules/conversions.fpas](../../../../src/fpas/compiler/compiler/semantic/rules/conversions.fpas) Proves integrality for float-to-integer casts using resolved types, symbols and immutable initializers.
  Only the two exact conversion functions in the standard math unit can send their input directly to a checked integer conversion.
- [rules/instances.fpas](../../../../src/fpas/compiler/compiler/semantic/rules/instances.fpas) Finds generic instances and applies the rules to each one.
- [rules/literals.fpas](../../../../src/fpas/compiler/compiler/semantic/rules/literals.fpas) Checks literal ranges, conversions, and bit selections.
- [rules/model.fpas](../../../../src/fpas/compiler/compiler/semantic/rules/model.fpas) Defines the context and the findings of a rule.
- [rules/ownership.fpas](../../../../src/fpas/compiler/compiler/semantic/rules/ownership.fpas) Checks copies and moves of resource values.
- [rules/runtime.fpas](../../../../src/fpas/compiler/compiler/semantic/rules/runtime.fpas) Checks runtime routines and raw memory operations.
- [rules/values.fpas](../../../../src/fpas/compiler/compiler/semantic/rules/values.fpas) Checks names, results, and open types in value positions.
- [foreign.fpas](../../../../src/fpas/compiler/compiler/semantic/interop/foreign.fpas) Validates external C signatures.

## Source

- [json.fpas](../../../../src/fpas/compiler/compiler/source/diagnostics/json.fpas) Serializes compiler diagnostics and string arrays to JSON.
- [diagnostics.fpas](../../../../src/fpas/compiler/compiler/source/diagnostics.fpas) Defines compiler diagnostics and reuses the previous end position for ordered ranges in one source.
- [hints.fpas](../../../../src/fpas/compiler/compiler/source/diagnostics/hints.fpas) Adds expected tokens, syntax hints, and local fixes.
- [directives.fpas](../../../../src/fpas/compiler/compiler/source/directives.fpas) Selects target-specific source without changing source offsets.
- [conditions.fpas](../../../../src/fpas/compiler/compiler/source/directives/conditions.fpas) Parses target conditions and directive arguments.
- [fingerprints.fpas](../../../../src/fpas/compiler/compiler/source/files/fingerprints.fpas) Computes content fingerprints and checks whether file metadata permits reuse.
- [identifiers.fpas](../../../../src/fpas/compiler/compiler/source/identifiers.fpas) Defines ASCII name and digit rules. The scanner, diagnostics and lint checks use the same byte ranges.
- [inputs.fpas](../../../../src/fpas/compiler/compiler/source/files/inputs.fpas) Records original source bytes and precomputed digests separately. Executable builds keep only digests.
- [listings.fpas](../../../../src/fpas/compiler/compiler/source/files/listings.fpas) Records the source names in a directory tree as a compiler input.
- [jsonfields.fpas](../../../../src/fpas/compiler/compiler/source/diagnostics/jsonfields.fpas) Reads and renders fields in compiler JSON documents.
- [layout.fpas](../../../../src/fpas/compiler/compiler/source/target/layout.fpas) Publishes shared layout and native service constants.
- [host.fpas](../../../../src/fpas/compiler/compiler/source/target/layout/host.fpas) Publishes the host adapter protocol constants.
- [origin.fpas](../../../../src/fpas/compiler/compiler/source/diagnostics/origin.fpas) Tracks the active source document, byte positions, line lookups, and compiler diagnostics for IR and lowering.
- [pathidentity.fpas](../../../../src/fpas/compiler/compiler/source/files/pathidentity.fpas) Computes path identities for cache records and executable ownership.
- [query.fpas](../../../../src/fpas/compiler/compiler/source/query.fpas) Defines source ranges and translates query positions to byte offsets.
- [scanner.fpas](../../../../src/fpas/compiler/compiler/source/scanner.fpas) Tokenizes FPAS and tracks token positions.
- [lexeme.fpas](../../../../src/fpas/compiler/compiler/source/scanner/lexeme.fpas) Scans numbers, text and trivia. It uses [`Std.Bytes.Scan`](../../std/bytes/scan.md) to skip ASCII runs, comments and quoted text. [`Std.Text.Utf8`](../../std/text/utf8.md) checks the remainder after the first non-ASCII byte.
- [characters.fpas](../../../../src/fpas/compiler/compiler/source/scanner/characters.fpas) Reads ASCII identifiers and digit runs. It skips separators when it assembles grouped digits.
- [lineindex.fpas](../../../../src/fpas/compiler/compiler/source/diagnostics/lineindex.fpas) Indexes line starts with `Std.Bytes.Scan.UntilEither` for source locations and stack traces. A CRLF pair starts one new line.
- [suggestions.fpas](../../../../src/fpas/compiler/compiler/source/diagnostics/suggestions.fpas) Ranks close names and reports unknown members with suggestions and fixes.
- [target.fpas](../../../../src/fpas/compiler/compiler/source/target.fpas) Provides the target OS, CPU architecture, ABI, format, executable suffix, C library candidate tags, and runtime stack limit.
- [text.fpas](../../../../src/fpas/compiler/compiler/source/text.fpas) Extracts UTF-8 source excerpts and attached comments. Directives, the formatter and the linter share its line boundaries. It finds CR or LF with `Std.Bytes.Scan.UntilEither` and advances across CRLF as a single break.
- [tokens.fpas](../../../../src/fpas/compiler/compiler/source/scanner/tokens.fpas) Reads tokens with the shared lexical routines.
- [names.fpas](../../../../src/fpas/compiler/compiler/source/units/names.fpas) Reads qualified unit names and recognizes the reserved SDK prefix.
- [wire.fpas](../../../../src/fpas/compiler/compiler/source/wire.fpas) Encodes little-endian words and frames. It uses [XXH64](../../std/bytes/xxh64.md) for wire checksums and [kernel.fpasm](../../../../src/fpas/compiler/compiler/source/wire/kernel.fpasm) for the FNV-1a checksum in executable owner records.
- [diagnostics.fpas](../../../../src/fpas/compiler/compiler/source/wire/diagnostics.fpas) Encodes and restores structured diagnostics on binary streams.
- [stream.fpas](../../../../src/fpas/compiler/compiler/source/wire/stream.fpas) Reads and writes bounded binary fields and interned strings.
- [builtins.fpas](../../../../src/fpas/compiler/compiler/source/units/builtins.fpas) Describes the routines of public units implemented by the compiler.

## Syntax

The parser reads directive-prepared UTF-8 and records byte offsets in a per-file node pool. It can resume after a cached heading and `uses` clauses. The cursor keeps token kind, spelling, and diagnostic in managed fields, while the node table header stores previous end and current start/end byte offsets.

- [nodes.fpas](../../../../src/fpas/compiler/compiler/syntax/nodes.fpas) Defines node kinds, category predicates, identifier ranges, and uses items.
- [pool.fpas](../../../../src/fpas/compiler/compiler/syntax/pool.fpas) Stores syntax files and nodes in pages and collects postfix selector chains.
- [cursor.fpas](../../../../src/fpas/compiler/compiler/syntax/cursor.fpas) Tracks lookahead and diagnostics. The parser can save a token to restore it after interpolation.
- [links.fpas](../../../../src/fpas/compiler/compiler/syntax/links.fpas) Updates numeric node fields through the table address and freezes the rows into immutable pages. The cursor keeps dynamic names in managed storage.
- [types.fpas](../../../../src/fpas/compiler/compiler/syntax/types.fpas) Parses type expressions, parameters, and constraints.
- [patterns.fpas](../../../../src/fpas/compiler/compiler/syntax/patterns.fpas) Parses patterns and case labels.
- [expressions.fpas](../../../../src/fpas/compiler/compiler/syntax/expressions.fpas) Parses expressions by operator precedence.
- [interpolation.fpas](../../../../src/fpas/compiler/compiler/syntax/interpolation.fpas) Builds a typed formatting call from an interpolated string.
- [statements.fpas](../../../../src/fpas/compiler/compiler/syntax/statements.fpas) Parses statements and blocks.
- [declarations.fpas](../../../../src/fpas/compiler/compiler/syntax/declarations.fpas) Parses declarations, routine bodies, annotations, and C imports.
- [parser.fpas](../../../../src/fpas/compiler/compiler/syntax/parser.fpas) Parses file headings and complete syntax trees.

## Unit cache

[`check` and `build` share checked units](../cli/cache.md#incremental-builds) in `.fpunit` packages, keeping encoded bodies alongside verified interfaces; SDK units share the archive buffer.
The checker visits imports first and collects interface and generic fingerprints in declaration order. Local objects depend on their source and imported public interfaces; SDK objects also depend on all imported sources.
The checker propagates effects and compares export facts before saving new summaries. The [pure function checker](../../language/functions/pure.md) follows resolved calls, constants, and inline callbacks; contract and worker checks also track indirect call targets.
The cache validates the flow summary version, exported facts, and parameter positions against the restored interface. Callback requirement changes alter the export fingerprint; only matching transitive fingerprints permit reuse of return facts and generic checks, allowing callers to keep bodies undecoded when public facts stay unchanged.
Explicit runtime builds use the [shared runtime cache](../cli/cache.md#runtime-unit-cache). Stage 1 uses `runtime build --force` to rebuild from the checkout.

- [stamps.fpas](../../../../src/fpas/compiler/compiler/analysis/checkcache/stamps.fpas) computes source, interface and flow fingerprints for local units and the standard library.
- [checkcache.fpas](../../../../src/fpas/compiler/compiler/analysis/checkcache.fpas) Loads and publishes `.fpunit` entries and reads `std.fplib`.
- [stdunits.fpas](../../../../src/fpas/compiler/compiler/analysis/stdunits.fpas) Encodes the checked interfaces and bodies for `std.fplib`.
- [cache.fpas](../../../../src/fpas/compiler/compiler/semantic/driver/cache.fpas) Reads the interface and restores syntax and checked bodies from bounded sections of the same archive.
- [summary.fpas](../../../../src/fpas/compiler/compiler/semantic/driver/cache/summary.fpas) Encodes public flow facts once, checks their digest and validates parameter positions before it updates the workspace.
- [surface.fpas](../../../../src/fpas/compiler/compiler/semantic/driver/cache/surface.fpas) Fingerprints public declarations and local definitions they reference.
- [syntax.fpas](../../../../src/fpas/compiler/compiler/semantic/driver/cache/syntax.fpas) Encodes validated syntax trees and restores them over current source bytes.
- [body.fpas](../../../../src/fpas/compiler/compiler/semantic/driver/cache/body.fpas) Saves and restores checked units with transactional rebinding.
- [places.fpas](../../../../src/fpas/compiler/compiler/semantic/driver/cache/places.fpas) Saves and restores the checked places of a unit.
- [identities.fpas](../../../../src/fpas/compiler/compiler/semantic/driver/cache/identities.fpas) Resolves symbol and type identities in the workspace that owns each deferred body. A type layout can refer only to earlier layouts.
- [symbols.fpas](../../../../src/fpas/compiler/compiler/semantic/driver/cache/symbols.fpas) Encodes declarations, record members, and source spans.

## Workspace

The workspace store resolves project references and SDK manifests, reusing verified bytes from an existing index. The file cache stores source bytes, prepared directives, headings, and syntax by normalized path.

- [files.fpas](../../../../src/fpas/compiler/compiler/workspace/files.fpas) keeps each source, its header, its fingerprint and its syntax together for one invocation. The build hashes the bytes it parsed.
- [store.fpas](../../../../src/fpas/compiler/compiler/workspace/store.fpas) Loads manifests and selects project graphs from the shared snapshot.
- [capture.fpas](../../../../src/fpas/compiler/compiler/workspace/capture.fpas) Records project manifests, source listings and the fingerprint of the archive that supplied the SDK index.
- [cachedirectory.fpas](../../../../src/fpas/compiler/compiler/workspace/cachedirectory.fpas) Resolves the configured cache directory for manifests and build artifacts.
- [members.fpas](../../../../src/fpas/compiler/compiler/workspace/members.fpas) Finds the source files in the namespaces of a project.
- [projectmodel.fpas](../../../../src/fpas/compiler/compiler/workspace/projectmodel.fpas) Defines project and workspace specifications.
- [projectchecks.fpas](../../../../src/fpas/compiler/compiler/workspace/projectchecks.fpas) Checks project references and overlapping namespaces.
- [unitindex.fpas](../../../../src/fpas/compiler/compiler/workspace/unitindex.fpas) Validates and indexes unit headings by canonical name.
- [sdkindex.fpas](../../../../src/fpas/compiler/compiler/workspace/sdkindex.fpas) Builds and reads the standard-library manifest index embedded in `std.fplib`.
- [fpunit.fpas](../../../../src/fpas/compiler/compiler/workspace/fpunit.fpas) Encodes, validates, and slices [`.fpunit` packages](unit-format.md).
- [fplib.fpas](../../../../src/fpas/compiler/compiler/workspace/fplib.fpas) Encodes, validates, and slices [`.fplib` archives](unit-format.md).

### Artifact cache

`check` and `build` share the artifact cache using the [stream encoding](#source) of `Compiler.Source.Wire.Stream`. `Cache.PublishCache` replaces rebuildable entries atomically; `Cache.Publish` also requests durable writes for SDK and runtime archives.

- [cache.fpas](../../../../src/fpas/compiler/compiler/workspace/cache.fpas) Stores and validates input digests and cached artifacts.
- [entries.fpas](../../../../src/fpas/compiler/compiler/workspace/cache/entries.fpas) Defines the artifact entry and its single encoding for the store and the garbage collector.
- [gc.fpas](../../../../src/fpas/compiler/compiler/workspace/cache/gc.fpas) Removes expired or over-budget records and refreshes entries on cache hits.
- [inventory.fpas](../../../../src/fpas/compiler/compiler/workspace/cache/inventory.fpas) Lists and classifies the entries of one cache directory for `fpas cache` and the collector.
- [policy.fpas](../../../../src/fpas/compiler/compiler/workspace/cache/policy.fpas) Resolves cache limits and classifies cache entries.
