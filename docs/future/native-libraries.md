# Native shared and static libraries

This is a proposal. All phases are open. The new build options and output files are design candidates.

Build a native library from one FPAS project. Distribute it with generated FPAS bindings and a C header.
An application must be able to use the library without the implementation sources.
Changing between shared and static linking must preserve the application's FPAS calls.

## Starting point

- A [units project](../pascal/program-structure/projects/projects.md) lists public units in `exports`.
  Other projects can import these units through `references`.
- The [WebAssembly build](../pascal/program-structure/cli/cli.md#webassembly-checks) selects individual routines with `--export`.
  The semantic driver checks them. Lowering records their names and routine slots.
- [C imports](../pascal/language/functions/c-imports.md#library-declarations) bind FPAS declarations to symbols in shared libraries.
  The SDK [builds CUI](../pascal/program-structure/build/cui-build.md) from C and distributes the resulting shared library.
- The [native backend](../pascal/program-structure/compiler/native-backend.md#linking) writes executables directly.
  Its [unit objects](../pascal/program-structure/build/unit-objects.md) and `std.fplib` serve compiler reuse.
  Keep these internal formats separate from the public C ABI and native archives.

## Producer and consumer workflow

1. Start with `fpas init library Calculator` or select an existing `units` project.
   For a workspace, use `--project` to select one member.
2. Select one output mode, `--shared` or `--static`, on `check` and `build`.
3. Repeat `--export Unit.Routine` for each public entry point, such as `Calculator.Add`.
4. Give `build` a destination directory. Use separate directories for each target and mode.
5. Add the generated `calculator.fpasproj` to the consumer's `references`.
6. Import `Calculator` as `Calc` and call `Calc.Add`.

The producer selects the native API explicitly. A new public helper must never become a binary export by accident.
Preserve the ordinary source build when neither option is present.
Keep the existing WebAssembly export rules. The proposal requires no new Pascal syntax.

| Target | Shared output | Static output |
| --- | --- | --- |
| Windows x86-64 | `calculator.dll` and import library `calculator_import.lib` | `calculator.lib` |
| Linux x86-64 | `libcalculator.so` | `libcalculator.a` |
| FreeBSD x86-64 | `libcalculator.so` | `libcalculator.a` |

Start with Windows and Linux. Enable FreeBSD after its [native target](../pascal/program-structure/projects/native-targets.md#freebsd-on-x86-64) passes the same tests on FreeBSD.
Static linking includes the selected archive members in the application. System libraries can still load dynamically.
Track fully static ELF executables separately in [runtime gaps](runtime-gaps.md#targets).

## Phase 1. Check the export contract

Extend the [semantic driver](../pascal/program-structure/build/compiler-source.md#semantic-model) to produce one checked description for each native export.
Use it for lowering, symbol tables, generated bindings and cache keys.

- Require one selected `units` project and at least one explicit export.
  Reject conflicting output modes, executable options, unsupported targets and ambiguous workspace selections.
- Resolve each name in an exported unit. Require one public, non-generic, top-level routine with an FPAS body.
  Reject duplicate names, ambiguous overloads, imported routines and unsupported signatures.
- Start with `int32` parameters by value and an `int32` result.
  Record parameter names, order, native types, calling convention, result layout and the selected routine.
- Derive the C name from the full unit path and routine name. Convert ASCII letters to lowercase and replace dots with underscores.
  Reserve a prefix for runtime services. Reject invalid C identifiers, reserved names and collisions after conversion.
  For example, `Calculator.Add` maps to `calculator_add`.
- Retain every selected routine and its reachable dependencies in development and release builds.
  Keep private helpers and runtime routines out of the public symbol table.

**Acceptance.** Compare diagnostics from `check` and `build` with fresh and cached inputs.
Test two exports that share a private helper. Verify both survive optimization.
Keep language diagnostics in the shared checker. Report broken lowering invariants as `FP9001`.

## Phase 2. Define calls and runtime ownership

Generate a wrapper for each entry point. Follow Microsoft x64 on Windows and System V AMD64 on Linux.
Keep FPAS frame layout, managed objects and internal calling conventions private.

1. Return a fixed-width status code from each C wrapper. Reserve zero for success.
2. Write a function result through a caller-owned output pointer only on success.
   For `calculator_add`, pass two 32-bit integers and a pointer to a 32-bit result.
3. Check required pointers before use. Document buffer bounds, lifetimes and caller obligations in both bindings.
4. Convert FPAS runtime diagnostics, including overflow and contract failures, to a failure status after cleanup.
   Keep the host process alive. Prevent unwinding across the C boundary.
5. Provide library-specific initialization, diagnostic retrieval and shutdown functions.
   Copy diagnostic text into a caller-owned buffer. Define its encoding and required size.

Initialize each library once before its first call. Keep initialization outside the Windows loader lock.
Run unit initialization in dependency order. Release resources in reverse order, including after partial initialization.
Keep each library's state separate from the host runtime and other linked libraries.
Do not install process-wide signal handlers or run a program entry point.

For the first release, serialize calls per library and reject recursive entry.
Keep diagnostics local to the calling thread. Wait for active calls before shutdown.
Make repeated shutdown safe. Reject calls after shutdown until a new initialization succeeds.

**Acceptance.** Exercise initialization failure, repeated calls, concurrent first use, overflow, diagnostic retrieval and shutdown from a C host.
Verify that failure leaves the output unchanged and that a second library still works.

## Phase 3. Generate both bindings

Generate the following files with every successful library build. Use the same checked description for both output modes.

| File | Purpose |
| --- | --- |
| `calculator.h` | Declare the C ABI, status values, lifecycle routines and ownership rules. Include C++ linkage guards. |
| `calculator.fpas` | Declare private `external` routines and public typed wrappers. Generate one source file per exported unit. |
| `calculator.fpasproj` | Export the generated units and identify the adjacent native artifact through a relative path. |
| `calculator.abi.json` | Record the ABI version, target, linkage, symbol signatures, dependencies and artifact digest. |

Preserve the unit paths, routine names and parameter names in the FPAS API.
Map status and output values to a typed FPAS `result`. Generate the same error type for both modes.
Keep lifecycle calls inside the binding and register cleanup before the runtime releases library handles.
Copy public documentation and applicable contracts into the generated API documentation.

Add a native dependency entry to the generated project manifest.
Associate each private library declaration with its native dependency by unit and declaration name.
Resolve paths from that manifest. Reject mismatched targets, missing files, duplicate providers and incompatible ABI versions.
Keep the generated project independent of the producer's workspace, cache and SDK installation path.

**Acceptance.** Generate twice from identical inputs and compare the files byte for byte.
Compile the header as C and C++. Check the generated FPAS project with an installed SDK.
Move the package to another directory and repeat the checks without the producer's sources.

## Phase 4. Build and consume shared libraries

- Extend the [PE writer](../pascal/program-structure/compiler/native-backend.md#pe-linking) with DLL headers, exports, base relocations and an import library for C callers.
- Extend the [ELF writer](../pascal/program-structure/compiler/native-backend.md#elf-linking) with position-independent code, shared object headers, dynamic symbols, relocations and a library name.
- Reuse the [dynamic loader](../pascal/program-structure/compiler/native-libraries.md) for generated shared imports.
  Deploy the library beside the executable and resolve it relative to that executable.
  Check the ABI version before the first application call.
- Report a missing file, version mismatch or missing symbol with the library path and expected interface.
  Preserve the lookup rules for existing hand-written C imports.

**Acceptance.** Load the library from FPAS and C. Start both hosts from a different working directory.
Inspect the exported symbols. Test a missing dependency and an incompatible replacement.
Replace the library with an ABI-compatible build and run the existing application again.

## Phase 5. Build and consume static libraries

1. Emit relocatable COFF objects for Windows and relocatable ELF objects for Linux.
2. Write indexed `.lib` and `.a` archives with deterministic member names and order.
3. Include the required runtime code. Give private symbols library-specific names or local visibility.
   Record required system libraries for the final link in the ABI manifest and the generated C header.
4. Resolve generated static imports at link time. Read the archive index and extract members until all reachable references resolve.
   Apply relocations in the native linker. Reject unsupported relocations, conflicting definitions and unresolved symbols.
5. Bind calls directly to the C wrappers. Omit dynamic lookup and deployment for the selected static library.

Limit the first FPAS archive reader to objects and relocations that the FPAS writer emits.
Verify the archive independently with the platform C linker.
Keep Windows import libraries distinct from static implementations.

**Acceptance.** Link two FPAS libraries into one FPAS program and one C program.
Include a shared private helper name in both libraries. Verify independent state and cleanup.
Remove the archives and any corresponding shared libraries before running the executables.
Inspect dependencies and confirm that unused archive members stay out of the executable.

## Phase 6. Extend the ABI and verify distribution

Add procedures, fixed-width integers, floating-point values, typed pointers and C layout records in that order.
Reuse [C type rules](../pascal/language/functions/c-imports.md#types) where both call directions agree.
Compare record sizes, offsets, alignment and register assignments against a C compiler on each target.
Use pointer and length pairs for borrowed buffers. Keep managed strings, arrays, closures and generic values inside FPAS.

- Include target, mode, export set, ABI version, runtime identity and dependency digests in build cache keys.
  Test a signature change, a private body change and a change of linkage.
- Publish the binary and bindings as one validated set. Preserve the last successful set on failure.
  Never replace unrelated user files or leave obsolete generated declarations in the package.
- Build the same consumer against both packages by changing only the project reference.
  Compare results and failure behavior in development and release builds.
- Run native tests on Windows and Linux. Run existing program, CUI, source library and WebAssembly tests.
  Verify bootstrap and SDK self-builds on each supported host.
- Publish the producer and consumer examples, ABI rules and troubleshooting steps in the handbook.
  Update CLI help, the agent reference and the tooling reference when each mode ships.

**Completion.** A clean FPAS application and a C application can use either package without hand-written bindings.
Neither build needs the producer's source tree. No additional third-party DLL is required.
