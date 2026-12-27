# WebAssembly backend for wasm32

## Phase 2. Emit freestanding modules

Build the first executable target with the [source pipeline](targets.md#build-from-source).
Use a scalar program, a small unit library and the runtime routines they require.
A freestanding module must instantiate without imports, a console, an argument list or a file system.

## Entry points

Instantiate the module without running application code. Keep initialization and shutdown explicit.

- For a program, export `fpas_main` with no arguments and one `i32` result.
  Run it once per instance. Return the [program exit code](../../pascal/std/process.md#routines) after cleanup. Return `-1` for an FPAS failure.
- For a library, use the proposed repeatable CLI option `--export Unit.Routine` on `check` and `build`.
  Allow it only for a single selected `units` project on `freestanding-wasm32`.
  Select public routines explicitly from that project's exported units.
  The [manifest exports](../../pascal/program-structure/projects/projects.md#namespaces) control unit visibility.
  They do not publish every routine to the host.
- Start with non-generic functions that take and return `int32` by value.
  Use qualified export names. Check visibility, ambiguous or duplicate names and unsupported signatures in the semantic driver.
  Initialize globals on the first call. Allow repeated successful calls.
  Export `fpas_close` to release library state once. Reject calls to library routines after shutdown.
- Preserve the full result range for library functions. After cleanup, propagate a failed call to the embedder as a tagged exception.
  Discard the failed instance. Keep managed references and internal allocator entry points private.

Export `memory` and a diagnostic accessor named `fpas_error` for both forms.
Reserve a bounded failure record before running user code. The accessor returns its `i32` offset or zero when no failure occurred.
Start the record with a 32-bit byte count followed by the UTF-8 diagnostic.
Keep the record valid until the host discards the instance. The host can inspect it after an FPAS failure.

## Lower the verified SSA

Use one FPAS backend for all [wasm32 targets](README.md#target-matrix).
Run target-independent optimizations on the checked module. Verify the resulting graphs and runtime entry signatures.
Skip the x64 instruction selector, register allocator and linker.

1. Map scalar SSA values and block parameters to typed WebAssembly locals.
2. Lower reducible graphs to nested blocks, loops, conditions and branches.
   Use a `br_table` dispatcher for irreducible control flow.
3. Transfer block arguments as parallel copies. Preserve both inputs when a loop swaps two parameters.
4. Use direct calls for known functions. Check table indices and signatures for indirect calls.
5. Reuse a tail frame only when all outstanding owners and borrows permit it.
   Update the shadow stack before `return_call` or `return_call_indirect`. Test deep self and mutual recursion.

## Linear memory

Retain the [FPAS layout](../../../src/fpas/compiler/compiler/source/target/layout.fpas) for runtime objects and frames.
Keep 8-byte slots, 80-byte object headers and 104-byte frames.
Represent `Mem.Address` in an FPAS slot as a zero-extended wasm32 address.
Keep memory offsets and function table indices distinct.

- Reserve address zero for null. Check for null before dereferencing a pointer.
- Define disjoint ranges for static data, the shadow stack and the heap. Check stack capacity before pushing a frame.
- Compute offsets and sizes in widened arithmetic. Check products, sums, alignment and the complete access range before narrowing.
  Require the address to fit in `i32` as an unsigned value. Check the start against the memory size before subtracting.
  Check the length against the remaining capacity.
  Apply the same rules to bulk copies, host buffers and C calls.
- Use [`i32.wrap_i64`](https://webassembly.github.io/spec/core/exec/numerics.html#op-wrap) only after proving the range.
  A high address must never alias a valid low address.
- Provide one page supplier for [raw allocation](../../../src/fpas/runtime/native/runtime/abi/raw.fpas) and the [managed heap](../../../src/fpas/runtime/native/runtime/heap/pagedir.fpas).
  Reuse freed blocks and 64 KiB pages. Distinguish zeroed pages from reused pages.
- Check the page delta before [`memory.grow`](https://webassembly.github.io/spec/core/exec/instructions.html).
  Test its `i32` result for `-1` before unsigned extension. On failure, leave allocator metadata unchanged.
  Widen the page count before converting it to bytes.

## Failures and cleanup

[WebAssembly traps](https://webassembly.github.io/spec/core/intro/overview.html) abort execution.
WebAssembly exception handling cannot catch a trap.

Check FPAS failure conditions before an instruction can trap or silently wrap.
Cover division by zero, signed division overflow, arithmetic overflow, invalid conversions, non-finite results and invalid spans.
Preserve the wrapping semantics of explicit FPASM operations.

Record the source site in the [shadow frame](../../pascal/program-structure/compiler/native-layout.md#frames-objects-and-owners) before a failing operation or call.
Route checked failures and `TermRaise` through one FPAS exception tag.
Capture the trace before unwinding. Use `try_table` and `throw` to implement the [cleanup rules](../../pascal/language/error-handling/resources.md#scope-exit-cleanup).
Release each owner once in reverse acquisition order. Keep the original failure primary if cleanup also fails.
Treat an unexpected engine trap as a host failure. Discard the instance without promising FPAS cleanup.

## FPASM baseline

Disable x86 CPU variants. A zero `FeatureTest` result still permits [baseline vector instructions](../../../src/fpas/std/bytes/scan.fpasm).
Lower scalar arithmetic, conversions and checked span operations directly. Test them with fixed buffers in the backend fixtures.
Lower `v16u8` operations to scalar lanes before [SIMD128](#phase-5-simd128) is available.
Check all 16 bytes before any store. Preserve lane order, masks and wrapping byte arithmetic.
Use existing portable units where the source selects them, as in [Std.Io.Streams](../../../src/fpas/std/io/streams.fpas).

## Binary output

Emit [core module sections](https://webassembly.github.io/spec/core/binary/modules.html) in specification order with the [byte buffer](../../../src/fpas/compiler/compiler/backend/code/buffer.fpas).
Check section sizes and signed and unsigned LEB128 encodings.
Include the tag section for defined exception tags and the data count section when code refers to data segments.
Keep host import selection outside the writer.

Store the owner and checksum in a final custom section. Update the [ownership check](../../../src/fpas/compiler/compiler/workspace/cache.fpas) to validate it.
Appending the [native trailer](../../../src/fpas/compiler/compiler/backend/output.fpas) as raw bytes would invalidate the module.
Validate the final file after adding metadata. Apply the [Phase 2 checks](verification.md#phase-2-freestanding-modules).

## Phase 5. SIMD128

Add an optional SIMD128 build profile. Keep the scalar profile as the default.
Select the profile before emission and include it in the cache identity.
An engine must validate every instruction in a module, including instructions on a branch that never executes.
Keep SIMD instructions out of the scalar module.

Lower the [byte vectors](../../pascal/program-structure/compiler/fpasm.md#byte-vectors) to `v128` loads, stores, splats, comparisons, addition, bitwise operations and masks.
Preserve checked spans and the first failing access. Keep x86 feature flags clear.
Compare both profiles with the same [Phase 5 inputs](verification.md#phase-5-webgl2-and-simd128).
