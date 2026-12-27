# Verification matrix for wasm32

Use these checks for the [proposed targets](README.md#target-matrix). Each phase adds checks to the preceding phases.
Record the compiler revision, host, target, tool versions, enabled features and results.
Keep generated files and logs in the ignored `.temp-data/` directory.

## Common checks

- Use native x86-64 Windows and Linux hosts. For WSL, keep the checkout and build outputs on the Linux file system.
- Run the [native release checks](../../pascal/program-structure/build/distribution.md#verification) on both hosts.
  Compare the candidate compiler and runtime archive with their respective self-builds byte for byte.
- For each language restriction, pair a rejected source with an accepted source.
  Compare diagnostic code, file, line and column across `check` and `build`. Repeat with a populated cache.
- From Phase 2, test development and release output. Validate the final module with all metadata present.
  Inspect imports, exports and feature requirements. Use Wasmtime for execution and Node.js as a second freestanding host.
- Compare each target with the same native inputs. Record exit status, output bytes and diagnostics separately.
  Use returned values and failure records for modules without streams.

## Phase 1. Target selection

Use the native SDK alone. Test the three proposed target names, the native default and an unknown name.

| Check | Pass criterion |
| --- | --- |
| Source, project and workspace | `check --target` selects the same target in the root, imported units and selected workspace references. |
| [Target directives](../../../tests/fpas/compiler/conformance/analysis/targetdirectives.fpas) | A new fixture selects a distinct value per OS and architecture. Inactive `#error` is ignored. Active `#error` gives `FP1111`. Malformed directives give `FP1110` in either branch. |
| Target restrictions | An unsupported operation fails in a direct call, a routine value and an imported wrapper. A portable operation from the same unit passes. |
| Cache isolation | Check native, freestanding, WASI, web and native again in one cache. Repeat in reverse order. Only entries for the selected target and inputs can match. |
| Build inputs | A source selection test excludes x64 objects and native runtime members. The compiler can read an installed SDK without modifying it. |

Phase 1 requires no cross-target executable. Test rejected builds here. Run successful builds as each target becomes executable.

## Phase 2. Freestanding modules

Use Wasmtime and Node.js with the exception and tail-call features required by the emitted code.
Supply an empty import object. Do not rely on WASI or browser services.

| Check | Pass criterion |
| --- | --- |
| Program and library | Instantiation has no application side effects. An explicit program call returns its status. Repeated scalar calls preserve the full `int32` range. Only selected routines and the documented runtime exports are visible. |
| Library lifetime | Initialize once across repeated calls. Close the instance and verify that no later call can restart the library. |
| Export selection | Reject private, ambiguous and duplicate names and unsupported signatures. Change the selected routines and verify that the export list changes on a cached build. |
| Control flow | Nested loops, a block-parameter swap and an irreducible graph return the reference values. Deep tail calls keep shadow stack usage bounded. |
| Checked failures | Overflow, division by zero, an invalid cast and a span violation report the correct FPAS site. Read the record with `fpas_error` after a program returns `-1` or a library raises its tag. |
| Engine trap | Inject an unexpected trap in a backend fixture. The host identifies the trap separately and discards the instance. |
| Address checks | Test zero, the last valid byte, a crossing access, an address above the 32-bit range and size overflow. Invalid writes leave neighboring bytes intact. |
| Allocation | Limit memory to force growth failure. Confirm unchanged allocator metadata, reuse after free and a controlled shadow stack limit failure. |
| Scalar FPASM | Run a baseline `v16u8` kernel with SIMD disabled. Check complete vectors, tails and failed stores without partial writes. |
| Module ownership | Rebuild with the same inputs and compare bytes. Verify reuse without the Linux execute bit. Corrupt the owner section and verify that the build protects the file. |

## Phase 3. Managed runtime and WASI

Run these groups in order. Only the second group requires host I/O.

1. **Freestanding runtime.** Run [numerics](../../../tests/fpas/compiler/numerics.fpas), [closures](../../../tests/fpas/compiler/closures.fpas) and [cleanup](../../../tests/fpas/runtime/resource-cleanup.fpas).
   Add strings, dictionary updates, cycles and live captures across heap growth.
   Check serial execution of independent graph nodes and array generation against native results and failure order.
   Trigger `panic`, a failed `Unwrap` and [a failure during cleanup](../../../tests/fpas/runtime/resource-cleanup-failure.fpas).
   Verify that releases run once in reverse order. Check the primary diagnostic and related failures.
   Require zero live managed bytes at shutdown. Repeat the check after `fpas_close` on a library with managed globals.
2. **WASI command.** Run the following checks under Wasmtime with only the declared permissions.
3. **Math.** Compare portable calculations with the [native accuracy cases](../../../tests/fpas/std/math/real.fpas) on both targets.
   Preserve each case's tolerance. Compare signed zero, exact rounding and failures separately. Inspect imports for native library dependencies.

| WASI check | Pass criterion |
| --- | --- |
| [Hello](../../../tests/fpas/compiler/hello.fpas) and [arguments](../../../tests/fpas/compiler/arguments.fpas) | Compare output bytes, status and empty standard error. Cover no arguments, an empty argument, UTF-8 and leading dashes. |
| [Mandelbrot](../../../tests/native/numerics/mandelbrot.fpas) | Compare standard output byte for byte with the [17-pixel](../../../tests/native/numerics/mandelbrot-17.pbm) and [200-pixel](../../../tests/native/numerics/mandelbrot-200.pbm) images. |
| Host services | Verify monotonic clock readings, environment lookup, random buffer length, short transfers, EOF and error propagation. |
| File capabilities | Read, write, seek and close inside a preopen. Deny an outside path and a write without rights. Repeat without preopens. |
| Exit and failures | Check deferred exit status, cleanup, diagnostic output and failure precedence. Inject a failed host call and verify the FPAS error. |
| Target switch | Alternate WASI and freestanding builds of a portable program at one output path. Verify imports, entry points and `Process.Platform()` after each switch. |

Isolate the producer and receiver from the [bounded mailbox case](../../../tests/fpas/std/execution/mailboxes.fpas) without its console calls.
Both `check` and `build` must diagnose unsupported task operations on each target. Never use a timeout as a passing result.

## Phase 4. Browser and CUI

Use Clang and `wasm-ld` for the CUI probe. Use Chromium and Firefox for the browser checks.
Build the sample separately with an installed SDK and no C toolchain.

- Compare C and FPAS sizes, alignment, offsets, aggregate calls, return values and callbacks.
- Inspect the web imports. Reject WASI dependencies and native CUI app calls. Verify `Process.Platform()` returns `'web'`.
- Force growth from both modules. Verify stable ranges, refreshed byte views, callback ownership and clean teardown.
  Reject an incompatible module. Repeat initialization after a partial failure.
- Compare desktop and web model transitions for the same clicks, scrolling, focus traversal, text input and theme changes.
  Test IME composition, denied clipboard access and a paste that completes after focus moves.
  Verify that unsupported jobs produce an explicit failure without blocking the browser.
- Capture software frames at 1x and 2x scale. Fix fonts, clock, viewport and theme for both captures.
  Record reference images and per-channel tolerances before comparison.
- Check resize during input, shutdown with a pending callback and idle operation without animation frames or polling timers.

## Phase 5. WebGL2 and SIMD128

- Compare WebGL2 with the Phase 4 references in both browsers. Include atlas growth, clipping, transparent edges and texture replacement.
  Lose the graphics context and verify software presentation without replaying input.
- Compare scalar and SIMD128 modules in Wasmtime and both browsers. Test lengths 0 through 33, unaligned spans and matches in lanes 0 and 15.
  Require identical bytes, masks and failure sites. Repeat with one cache to exclude profile mix-ups.
- Record module size, startup time, peak linear memory and frame or kernel time for each profile.
  Measure one optimization at a time with the same inputs.
