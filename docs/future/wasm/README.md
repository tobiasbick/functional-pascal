# WebAssembly targets for wasm32

This proposal covers wasm32 only. All five phases are open.
The [published compiler](../../pascal/program-structure/projects/native-targets.md) emits native x86-64 executables.
The scope of this work is documentation only. Implementation requires a separate request.

## Goal

Cross-compile FPAS programs and unit libraries on Windows and Linux x86-64 hosts.
Keep the C11 bootstrap unchanged. Preserve native SDK builds on both hosts.
Generate core WebAssembly modules directly in FPAS from verified SSA.
Standalone builds must work without LLVM, Emscripten or an external linker.

## Target matrix

Each proposed `--target` value selects one host interface.
All three targets use `target.arch = 'wasm32'`, one linear memory with `i32` addresses and the `.wasm` suffix.

| Target | `target.os` | Host contract |
| --- | --- | --- |
| `freestanding-wasm32` | `'freestanding'` | No imports. An embedder calls a program entry or selected scalar library routines. |
| `wasi-wasm32` | `'wasi'` | A command exports `_start` and memory. It imports the required WASI Preview 1 operations. |
| `web-wasm32` | `'web'` | A browser host drives a `Std.Ui.Mvu` session and presents `Std.Ui.Gui` views through CUI. |

Keep 8-byte FPAS runtime slots. Use the wasm32 C ABI for C data and calls.
The [memory rules](backend.md#linear-memory) apply to all three targets.
Require WebAssembly exception handling for FPAS failures and tail calls for eligible recursive calls.
Check these features on each test engine. Keep SIMD128 optional.

## Work order

Run the [verification checks](verification.md) for each phase before starting dependent work.

| Phase | Deliverable | Completion check |
| --- | --- | --- |
| 1 | [Target selection and build inputs](targets.md) | Check the same sources for all three targets. Show correct branch selection, diagnostics and cache isolation on both hosts. |
| 2 | [Freestanding backend](backend.md) | Run a scalar program and call a library routine without imports. Verify checked failures and memory limits. |
| 3 | [Managed runtime and WASI](runtime.md) | Verify ownership and cleanup without host services. Then compare console output, arguments and files under Wasmtime. |
| 4 | [Browser host and CUI](cui.md) | Run a desktop MVU view in a browser with software rendering. Verify input, idle behavior and shutdown. |
| 5 | [WebGL2](cui.md#phase-5-webgl2-presentation) and [SIMD128](backend.md#phase-5-simd128) | Verify each optimization independently against its software or scalar reference. |

The browser host reuses the managed runtime. It must not depend on WASI imports.
Keep the software renderer and scalar kernels available after Phase 5.

## Scope and decisions

- Confirm the target names and the proposed [library export selection](backend.md#entry-points) before changing the CLI.
- Use source builds for the runtime and standard library. Defer a compiled WebAssembly archive until measurements justify it.
- Exclude the Component Model, threaded execution, general task scheduling and a game host from these phases.
- Obtain explicit approval before changing FPAS syntax or adding a third-party binary to the SDK.
  The [CUI delivery decision](cui.md#build-and-distribute-cui) applies before packaging a browser module.

See the [future work index](../README.md) for related proposals.
