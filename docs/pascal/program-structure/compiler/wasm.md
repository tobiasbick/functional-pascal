# Freestanding WebAssembly modules

Use `fpas build --target freestanding-wasm32` on Windows or Linux x86-64.
The compiler emits one core WebAssembly module with no imports and no start function.
The host needs WebAssembly exception handling with `try_table` and tail calls.
The SDK does not include an engine.
For a program with standard streams or files, see [WASI commands](wasi.md).

## Run the compiler test

1. Build the [scalar fixture](../../../../tests/fpas/compiler/wasm/scalar.fpas) with the native SDK. Check for exit status 61.
2. Run `fpas build --target freestanding-wasm32 tests/fpas/compiler/wasm/scalar.fpas .temp-data/scalar.wasm`.
3. Run `wasmtime run -W exceptions=y -W tail-call=y --invoke fpas_main .temp-data/scalar.wasm`. Check for 61.
4. In Node.js, compile the same bytes with `WebAssembly.Module`. Check that `WebAssembly.Module.imports` returns an empty array.
5. Instantiate the module with an empty import object. Call `instance.exports.fpas_main()` once and check for 61.
6. Repeat with `--release`. Run the [runtime fixture](../../../../tests/fpas/compiler/wasm/freestanding.fpas) in both modes. Check for 20.

The [conformance tests](../../../../tests/fpas/compiler/conformance/build/wasmscalar.fpas) check sections, selected exports, source builds, cache reuse, output permissions and ownership.

## Host contract

The [entry wrappers](../../../../src/fpas/compiler/compiler/backend/wasm/entries.fpas) initialize globals on the first call.
For a program, `fpas_main()` returns the exit status as an `i32`. The default is zero.
An FPAS failure returns `-1` after cleanup. Use a new instance for another run.

For a library, select a single `units` project and pass [one or more exports](../cli/cli.md#webassembly-checks).
Call the selected functions by their qualified names. Each argument and result uses a signed `i32`.
Calls share the instance's globals. Call `fpas_close()` to release them.
A failed library call or a call after shutdown throws the private FPAS exception.

Both forms export `memory` and `fpas_error()`. A zero result means that the instance has no failure record.
For a nonzero offset, read a little-endian 32-bit byte count followed by that many UTF-8 bytes.
Read the record after the call. Memory growth can invalidate a view of the old buffer.
Discard a failed instance. An unexpected engine trap can bypass FPAS cleanup.

## From checked source to a module

The [build driver](../../../../src/fpas/compiler/compiler/output/incremental.fpas) loads the selected FPAS runtime sources.
The [writer](../../../../src/fpas/compiler/compiler/backend/wasm/writer.fpas) verifies SSA before and after the graph passes.
In both build profiles, [array initialization](../../../../src/fpas/compiler/compiler/ssa/passes/arrayinit.fpas) replaces eligible counted loops that append one scalar at a time with a single allocation and indexed stores.
It follows calls, initializers, closure bodies, graph nodes, release routines and runtime entries.
The [binary writer](../../../../src/fpas/compiler/compiler/backend/wasm/binary.fpas) encodes lengths and indices as unsigned LEB128 and constants as signed LEB128.

The [scalar emitter](../../../../src/fpas/compiler/compiler/backend/wasm/scalar.fpas) uses `i64` words and `i32` Boolean values.
The [control flow emitter](../../../../src/fpas/compiler/compiler/backend/wasm/control.fpas) orders the dominator tree by reverse postorder.
Irreducible loops use a block dispatcher. Each edge reads all source arguments before it writes any destination.
The [closure dispatcher](../../../../src/fpas/compiler/compiler/backend/wasm/calls.fpas) checks table indices and signatures before indirect calls.
Independent graph nodes run serially in dependency order. Array generators visit indices in order.

[Integer checks](../../../../src/fpas/compiler/compiler/backend/wasm/integer.fpas) guard checked operations and conversions.
[Numeric operations](../../../../src/fpas/compiler/compiler/backend/wasm/numbers.fpas) use core instructions and the FPAS software number runtime with a [linear memory adapter](../../../../src/fpas/runtime/native/runtime/wasm/objects.fpas).
[FPASM kernels](../../../../src/fpas/compiler/compiler/backend/wasm/kernels.fpas) use scalar lanes by default. Each vector store checks its complete range before the first write.
The freestanding target supports a subset of the standard library.
[Raw memory operations](../../../../src/fpas/compiler/compiler/backend/wasm/memory.fpas) check byte ranges before narrowing addresses to wasm32.
On the freestanding and WASI targets, `C.Allocate` uses zeroed linear memory with up to eight-byte alignment.
[`C.CopyBytes`](../../std/interop-c.md#copy-a-byte-range) converts a contiguous range to the eight-byte element slots of a wasm32 array.
The runtime fixture checks a nonzero offset, embedded zeros, byte values above 127 and an empty copy.
The [target checks](../cli/cli.md#webassembly-checks) report `FP3095` at a use of an unavailable operation.

## SIMD128

For any wasm32 target, add `--simd128` to `check` and `build`.
The [SIMD emitter](../../../../src/fpas/compiler/compiler/backend/wasm/simd.fpas) uses 128-bit instructions for `v16u8` loads, stores, splats, equality, bitwise OR, wrapping addition and masks.
The emitter keeps packed intermediate vectors in `v128` locals. The [scan benchmark](../../../../tests/fpas/compiler/wasm/scan.fpas) checks both delimiter paths at all 16 start offsets.
It packs the low bytes of 16 FPAS slots and zero-extends the result on store.
It checks the complete span before the first load or store. The option keeps x86 feature tests false.
A module that contains SIMD instructions requires an engine with SIMD128 at validation time.
Use separate output paths to distribute both profiles. The [cache test](../../../../tests/fpas/compiler/conformance/build/wasmsimd.fpas) alternates profiles at one path.

Build [vectors.fpas](../../../../tests/fpas/compiler/wasm/vectors.fpas) and [short.fpas](../../../../tests/fpas/compiler/wasm/short.fpas) with `--target freestanding-wasm32`.
Keep [lanes.fpasm](../../../../tests/fpas/compiler/wasm/lanes.fpasm) next to both programs.
Name the outputs `vectors-scalar.wasm` and `short-scalar.wasm`.
Repeat with `--simd128` and the suffix `-simd128.wasm`.
Expect `fpas_main` to return 0 for the vector checks and -1 for the short store.

## Memory and cleanup

The [machine layout](../../../../src/fpas/compiler/compiler/backend/wasm/machine.fpas) reserves a diagnostic record below the shadow stack.
Each call reserves its slots, root map and private scratch region before it starts.
The [memory emitter](../../../../src/fpas/compiler/compiler/backend/wasm/memory.fpas) checks complete byte ranges before narrowing addresses.
The [page supplier](../../../../src/fpas/compiler/compiler/backend/wasm/heap.fpas) reuses free blocks and grows memory up to 4096 pages.

[Objects](../../../../src/fpas/compiler/compiler/backend/wasm/objects.fpas) use 80-byte headers and 8-byte fields.
For counted byte arrays with 64 KiB to 32 MiB of payload, the browser emitter groups requests into reusable capacities.
It allows space for the CUI allocator prefix, page alignment and the region link. Each byte occupies one 8-byte field.
The logical count and transfer size remain exact.
The browser heap keeps free buffers with at least one unused page intact while the current region has room for a new allocation.
This lets successive [file reads](../../std/ui/gui/browser-files.md) reuse large buffers across frames.
In release builds the [ownership pass](../../../../src/fpas/compiler/compiler/ssa/passes/exclusive.fpas) identifies indexed updates that consume an array.
The emitter can reuse the last private byte array in the current call for these writes.
The shadow frame retains the array until another update replaces it or a possible alias clears the slot.
The first write copies the array. All writes still check the index.
Build the [pixel fixture](../../../../tests/fpas/compiler/wasm/pixels.fpas) with `--target freestanding-wasm32 --release`.
Invoke `fpas_main` and check for zero. It verifies all four channels of 103680 pixels and retained copies.
The [collection emitter](../../../../src/fpas/compiler/compiler/backend/wasm/collections.fpas) packs arguments for the [FPAS collection routines](../../../../src/fpas/runtime/native/runtime/wasm/collections.fpas).
For [`Printable` values](../../language/types/generics.md#type-constraints), the [text adapter](../../../../src/fpas/runtime/native/runtime/wasm/text.fpas)
calls the [shared renderer](../../../../src/fpas/runtime/native/runtime/assertions/values.fpas).
The [layout writer](../../../../src/fpas/compiler/compiler/backend/wasm/layouts.fpas) emits the descriptors and names reachable from each displayed type.
Relative offsets keep names valid when the browser relocates the module.
[Managed storage](../../../../src/fpas/runtime/native/runtime/wasm/storage.fpas) records the payload size and child layout.
[Text conversion](../../../../src/fpas/runtime/native/runtime/wasm/text.fpas) handles UTF-8, Unicode scalars and decimal integers.
[Root maps](../../../../src/fpas/compiler/compiler/backend/wasm/roots.fpas) describe global and local references and the child fields of each managed allocation.
The low bit of each child code identifies managed fields. Other bits distinguish aggregate, string, number, opaque and floating-point fields.
[Structural equality](../../../../src/fpas/runtime/native/runtime/wasm/equality.fpas) uses the codes to compare nested values.
It queues each pair of distinct child addresses once. Equal rows can share subtrees or use separate allocations.
The [collector](../../../../src/fpas/runtime/native/runtime/wasm/collector.fpas) rebuilds reference counts from the roots and releases unreachable blocks, including cycles.
It runs at allocation thresholds and on return from a library call. The live payload byte count is available to backend tests at offset 8216.
Shutdown clears the count and resets the heap. Memory pages can remain allocated to the instance.
[Scoped owners](../../../../src/fpas/compiler/compiler/backend/wasm/owners.fpas) release in reverse order. A failure during cleanup appends to the original diagnostic.

## Binary layout

The final custom section has the name `FPASOUT1`.
Its payload after the name contains the 8-byte owner ID and the 4-byte checksum.
The checksum covers all preceding bytes, including the section header and owner.
The [output check](../../../../src/fpas/compiler/compiler/workspace/cache.fpas) validates the section before it accepts an image without a matching receipt.
On Linux, the [publisher](../../../../src/fpas/compiler/compiler/backend/output.fpas) writes modules with mode `0644`.
