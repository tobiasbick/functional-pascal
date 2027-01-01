# AGENTS

FPAS is a functional-first Pascal language with selected Ada conventions. Do not assume compatibility with Delphi or Free Pascal.
The compiler, runtime and standard library use FPAS. A generated C11 snapshot builds Stage 1.
Start with the [agent reference](docs/pascal/agents/README.md) and load the topics needed for the task.

FPAS is under active development.
Report problems in the language, syntax, semantics, compiler, standard library or tools, and share ideas for improving the language, CLI, tools, and workflows.

## Approach

- This is a hobby project. Avoid backward compatibility, omit implementation history, prefer clear rewrites over patches, and keep solutions small.
- Make architecture and implementation decisions autonomously and fix errors you encounter, there are no pre-existing errors. Obtain explicit user approval before changing FPAS syntax or adding a third-party DLL.
- Prefer one canonical syntax per language construct. Avoid synonyms, alternative spellings and compatibility syntax. New syntax must provide a distinct semantic or practical benefit. Close agreed baseline gaps in [open gaps](docs/future/README.md) before extending the language.
- Keep temporary scripts, logs, patches, measurements, and scratch clones or worktrees in the ignored `.temp-data/` directory.

## Project layout

- `src/snapshot/` holds the generated Windows and Linux compiler snapshots and shared C11 support headers. `src/cui/` holds the CUI adapters. Keep C tests in `tests/bootstrap/` and vendored C in `third-party/`.
- `src/fpas/compiler/` holds the production compiler.
- `src/fpas/runtime/` holds the runtime that Stage 1 compiles for the published compiler (copied to `bin/runtime/`).
- `src/fpas/std/` holds the standard library (copied to `bin/std/`). Follow the [namespace policy](docs/specs/std-namespaces.md) for `Std.*` names and paths.
- `tests/bootstrap/` holds Stage 1 conformance tests, C support tests and C test libraries, `tests/fpas/` holds FPAS compiler, language, and standard-library tests, and `tests/native/` holds native runtime, FFI, CLI, and end-to-end tests.
- Keep sample applications in `apps/`, runnable examples in `examples/`, benchmarks in `benchmarks/`, helper tools in `tools/`, and documentation in `docs/`.
- Keep each application portable. Its workspace, tests, assets and documentation must work with an installed SDK outside this checkout. Keep application paths out of compiler code, SDK builds, tests and handbook pages.
- Use `Std.Ui.Mvu` for interactive applications. Group each feature's model, update, view and tests by feature. Keep navigation and shared state in the application shell. Use `Std.Ui.Gui` or `Std.Ui.Tui` for widgets.
- Use the [compiler source map](docs/pascal/program-structure/build/compiler-source.md) to find the owner of a compiler change.

## Bootstrapping

- Put all language checks in the shared parser and semantic driver. Record resolved types, calls, argument slots and other decisions there. Pass only a checked target to lowering. Lowering, image generation, SSA and backends must never issue language diagnostics. Report broken lowering invariants as `FP9001`. Test each rule with matching `check` and `build` failures and a successful build. Include cached checks.
- Build the compiler and runtime from source, keep compiler IR in memory, and build and run native executables.
- Maintain one compiler in FPAS. Generate the [C11 snapshot](docs/pascal/program-structure/build/snapshot.md) with `fpas sdk snapshot NEW_DIRECTORY` on each host. Change the emitter or support headers instead of editing generated C. Check that Stage 1 builds the native runtime and compiler after a change to the bootstrap inputs.
- Run `./bootstrap.sh` on x86-64 Linux or WSL, or `.\bootstrap.ps1` on x86-64 Windows with MSVC. Use `fpas sdk build` and `fpas sdk test` for later edits. The build publishes the SDK to `bin/` (`fpas` or `fpas.exe`, `std/`, `runtime/`, `docs/`, `cui.dll` or `libcui.so`, and `LICENSE/`). Treat `.bootstrap/` and `bin/` as build outputs. See [Bootstrap](docs/pascal/program-structure/build/bootstrap.md) for the wrappers, full tests and distribution.
- On WSL, choose any checkout directory on the distribution's Linux filesystem. Keep `.bootstrap/` on that filesystem and use Linux tools. On Windows, use Windows tools on the Windows filesystem.
- The published compiler loads its sibling `std/` directory. Override roots with `--std-root DIR` and `--runtime-root DIR`, and inspect both with `fpas env`.
- Keep frame layout, object layout, and raw memory aligned across the FPAS compiler, IR verifier, native and C11 emitters, and `src/fpas/runtime/` in the same change. Read [Frame and object layout](docs/pascal/program-structure/compiler/native-compiler.md#frame-and-object-layout) and [Runtime routines](docs/pascal/program-structure/compiler/compiler-ir.md#runtime-routines).

## Third-party DLLs

- Ask the user before adding any third-party DLL—including DLLs from other installed applications—to FPAS, the build, tests, or a distribution. Name the source, version, license, and purpose. The vendored CUI library is already part of the published toolchain.

## Safe C

- Make ownership and lifetimes explicit, initialize each object before use, and release owned resources on success and on failure.
- Pass each buffer length with its pointer. Check lengths, indices, integer conversions, and size arithmetic before allocation or pointer arithmetic.
- Check each allocation and I/O result. Report malformed input and other recoverable failures with a diagnostic.
- Keep compiler warnings enabled. Enable AddressSanitizer and UndefinedBehaviorSanitizer when debugging C bootstrap code on a toolchain that supports them.

## Code

- Keep each source and Markdown file on one concern. Group related files by topic and match FPAS unit names to those paths. Split or move any file that mixes concerns in the same change. Fix when you encunter a existing file that violates this.
- Avoid directories with more then one concern, split them into subdirectories. Fix when you encunter a existing directory that violates this.
- Write code comments in English. Use `fpas-docs-ste` when creating, editing, or reviewing Markdown files.
- Put a relative Markdown link labeled `Documentation` in the first comment of each new or changed first-party source file (including examples, tests, and build scripts; keep a required shebang first; in FPAS, leave one blank line before declaration comments), and link each exact source file from its owning Markdown page. Update both links when adding, moving, or repurposing a file.
- Document each public type, routine, and member in source with its purpose, parameters, type parameters, and return value.
- Keep the [agent reference](docs/pascal/agents/README.md), [tooling reference](docs/pascal/agents/tooling.md), and [CLI reference](docs/pascal/program-structure/cli/cli.md) current.

### FPas do's

- Put `requires` and `ensures` contracts on public library routines and program entry routines to state caller obligations and successful-return guarantees; let internal helpers rely on them.
- Separate setup, validation, processing, and reporting with one blank line and keep related bindings together.
- Write Markdown in `//` comments.
- Write beautiful code.

### FPas don'ts

- Do not write requires true; and ensures true;. When there is nothing to check, do not use them. Delete findings of this.

## Before every commit

- If staged changes affect only `.md` files, skip FPAS formatting, format checks, and builds, and run the staged review below.
- Otherwise, format every new or changed `.fpas` file (or all tracked formattable `.fpas` files when formatter output changes), preserve intentional lexical errors in negative tests, verify with `bin/fpas fmt --check` on the active target, and stage the formatted files before review.
- Inspect the staged diff, file names, and full staged file contents for secrets, credentials, personal data, and machine-specific data (API keys, private keys, tokens, passwords, contact details, host names, user names, private addresses, and machine-specific paths or IDs). Remove or anonymize each match and repeat the full review until clean. Keep sensitive values out of commits, chat replies, reports, and logs.

## Dogfooding

- Write helper scripts and tests in FPAS. Use Python, JavaScript, or shell only for gaps in [dogfooding gaps](docs/future/dogfooding-gaps.md). See the [Pascal handbook](docs/pascal/README.md) for the language and built-in units.
- On Linux, run `bin/fpas build source.fpas ./output` and `./output`. On Windows, run `bin/fpas.exe build source.fpas ./output.exe` and `./output.exe`. Diagnostics report `Path:Line:Column:`.
- Check the workspace with `bin/fpas check fpas.workspace`. Split large programs into units; see [units](docs/pascal/program-structure/projects/units.md) and [projects](docs/pascal/program-structure/projects/projects.md).
