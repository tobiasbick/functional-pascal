# Phase 1. Select the wasm32 build target

Give each compilation one target from the [target matrix](README.md#target-matrix).
Phase 1 must support semantic checks without a WebAssembly engine, a runtime archive or a working emitter.

## Separate host and target

Keep [HostTarget](../../../src/fpas/compiler/compiler/source/target.fpas) for the running compiler, SDK tools and native defaults.
Resolve source paths and read files with the host's path rules.
Pass the selected build target through source loading, analysis, lowering and output.

- Record the OS, architecture, host interface, output format, filename suffix, C ABI and available operations in one target description.
- Use `wasm32` for the CPU, `i32` for memory and table indices, and ILP32 for C data.
  Keep the FPAS slot size separate from the C pointer size.
- Select runtime platform routines by build target. Audit branches that select Linux for every non-Windows target.
  When each target can run, verify that [Process.Platform](../../../src/fpas/runtime/native/runtime/abi/values.fpas) agrees with `target.os`.
- Keep the native PE32+ and ELF paths for their respective hosts.

## Select sources and check capabilities

Use [ReadTarget](../../../src/fpas/compiler/compiler/source/directives.fpas) for source snapshots, including imported units and runtime sources.
Preserve the [directive rules](../../pascal/language/basics/target-directives.md#source-selection) and original source locations.
Check directive syntax in every branch. Report `FP1110` for malformed directives.
Report `FP1111` only for an active `#error`. Keep formatter discovery independent of the selected target.

Use the same semantic driver for `check` and `build`.
Record the selected imports, call signatures, export roots and target restrictions in the checked target.

- Record capability requirements per routine. Propagate them through imported interfaces and cached declarations.
  Report an unsupported use at its FPAS source location. Check direct calls, routine values and imported wrappers.
  Keep portable operations available when another routine in the same unit needs a different host.
- Separate a missing target operation from a host denying access at run time.
  Apply the [runtime capability rules](runtime.md#unsupported-operations) before lowering.
- Resolve [foreign declarations](../../../src/fpas/compiler/compiler/semantic/interop/foreign.fpas) against the target's host interface.
  Do not infer a Linux shared library from a missing Windows match.
- Reserve `FP9001` for broken compiler invariants. The emitter must never diagnose a language rule.

## Select inputs and outputs

Share the target option between the [command definitions](../../../src/fpas/compiler/compiler/cli/commands/commandline.fpas) and the [build driver](../../../src/fpas/compiler/compiler/cli/commands/build.fpas).
Accept `--target` on `check` and `build` for source files, projects and workspaces.
Apply it to every selected project and its references. Preserve [workspace selection](../../pascal/program-structure/projects/projects.md#selecting-one-workspace-project).

Omitting the option selects the native host. An unknown name must produce a usage error with the supported names.
Use the target suffix for default program outputs. Keep explicit output paths and protect unrelated files.
Keep the existing check-only behavior for a `units` project unless the build explicitly [selects exports](backend.md#entry-points).
Keep native execution commands on the host. A cross-build must never start the output.

## Build from source

Define the following build path in Phase 1. Connect the emitter in Phase 2.
Choose the backend before preparing [native objects](../../../src/fpas/compiler/compiler/output/native.fpas) or entering the [x64 generator](../../../src/fpas/compiler/compiler/backend/executable.fpas).
The [native runtime archive](../../pascal/program-structure/build/runtime-archive.md#members-and-references) supplies machine code and signatures.
An archived routine has no SSA body. [Prebuilt unit objects](../../pascal/program-structure/build/unit-objects.md#build-and-link-flow) can also skip SSA construction.

1. For wasm32, read the selected runtime and standard-library sources from the SDK or configured roots.
2. Bypass native `.fpar` files, native `std.fplib` bundles and cached x64 code in both development and release builds.
3. Select a runtime root with only the required platform adapters. Exclude native process, thread and library bindings at source selection.
   Check the target runtime sources and bind runtime entries to their definitions.
   Lower each required body into the same in-memory SSA module as the application.
4. Verify that every reachable routine has a body or an explicit target import before emission.
   Keep the SDK read-only. Report missing source inputs with their selected roots.

## Isolate cached results

Include the target name and relevant ABI and feature settings in [unit checks](../../../src/fpas/compiler/compiler/analysis/checkcache.fpas),
[project receipts](../../../src/fpas/compiler/compiler/cli/commands/projectcheck/receipt.fpas) and [incremental builds](../../../src/fpas/compiler/compiler/output/incremental.fpas).
Validate target and source fingerprints before reusing semantic data.
Include runtime dependencies, export selection and build mode in the build receipt.
Keep file ownership tied to the source or project. The same owner can replace its output when the target changes.
Require an exact target match for reuse, even when two targets use the same suffix.
Treat `.wasm` files as data. On Linux, publish and reuse them without the execute bit.

Use the [Phase 1 checks](verification.md#phase-1-target-selection) for selection and cache isolation.
Verify actual output replacement when the corresponding emitters are available.
