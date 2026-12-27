# Raw atomic memory operations in the C bootstrap compiler

The [bootstrap compiler](bootstrap-source.md) uses `Runtime.Memory` to build the runtime for Stage 1.
Its [runtime source writer](../../../../src/bootstrap/output/runtime_source.c) emits C for the bundled runtime.
For a program that calls the same operations, the bootstrap compiler emits x86-64 instructions directly.
The FPAS compiler handles managed cells and FPASM kernels.

## Address and ownership

Each operation on a cell takes a `Base` address and a `uint64` byte `Offset`.
The suffix `I32`, `U32`, `I64` or `U64` selects the integer type.
The [catalog](../../../../src/fpas/compiler/compiler/source/units/atomics.fpas) lists the signatures.

The caller must keep the cell alive and at the same address until the last worker releases it.
While workers share the cell, all accesses must use atomic operations of the same type.
Do not copy, clear or free the live cell.

The generated code rejects a null base, unsigned addition overflow and a sum that lacks natural alignment.
The sum must be a multiple of four for a 32-bit cell or eight for a 64-bit cell.
The checks cannot verify the allocation size or lifetime.
In an ordinary routine, an invalid address causes `FP5101: Invalid atomic address or alignment`.
In a [runtime routine](../compiler/compiler-ir.md#runtime-routines), the same error calls `fpn_raw_fail`.

## Operation and ordering

The first five names in the table require an integer suffix.
Both backends return the previous value for each read-modify-write operation.

| Name | Ordering and effect | Direct x86-64 instruction |
| --- | --- | --- |
| `AtomicLoad` | Read with acquire ordering. | `MOV` |
| `AtomicStore` | Write with release ordering. | `MOV` |
| `AtomicExchange` | Replace the value with acquire-release ordering. | `XCHG` with memory |
| `AtomicCompareExchange` | Write `Desired` only if the observed value equals `Expected`. Success has acquire-release ordering. Failure has acquire ordering. | `LOCK CMPXCHG` |
| `AtomicFetchAdd` | Add `Delta` with acquire-release ordering. The sum wraps at the cell width. | `LOCK XADD` |
| `AtomicFence` | Issue a sequentially consistent fence. | `MFENCE` |
| `CpuPause` | Give the CPU a spin hint without synchronization or a scheduler yield. | `PAUSE` |

Compare-exchange cannot fail spuriously.
It returns the observed value on success and failure.
Both backends extend a signed 32-bit result to the full register width.

## Verification and emission

The [lowering pass](../../../../src/bootstrap/lowering/runtime.c) evaluates arguments in source order.
It copies each argument to its parameter slot in a contiguous register range.
The [instruction](../../../../src/bootstrap/ir/program.h) stores the optional destination, first argument, argument count and operation code.
The operation codes match [Compiler.Ssa.Opcodes](../../../../src/fpas/compiler/compiler/ssa/opcodes.fpas).

The [instruction verifier](../../../../src/bootstrap/ir/verify/instructions/instruction.c) uses the [runtime rules](../../../../src/bootstrap/ir/verify/instructions/runtime.c) to check types, register roles and range limits.
The [flow verifier](../../../../src/bootstrap/ir/verify/flow.c) checks all inputs before it marks the destination as initialized.
The [register access table](../../../../src/bootstrap/ir/program.c) gives stores, fences and pauses no destination.
The [effect checks](../../../../src/bootstrap/analysis/effects.c) reject these operations in contracts and `array.GenerateParallel` callbacks.
When the [graph builder](../../../../src/bootstrap/lowering/inputs.c) removes unused inputs, it adjusts the destination and argument range together.
The [graph verifier](../../../../src/bootstrap/ir/verify/graph/effects.c) also excludes raw memory from parallel graphs.

The [C instruction writer](../../../../src/bootstrap/output/runtime_instructions.c) selects a [helper](../../../../src/bootstrap/runtime/source_atomics.h) for the cell width.
On Windows, the helpers use MSVC intrinsics and compiler barriers around naturally aligned loads and stores.
On Linux, they use the compiler's atomic built-ins.
The [direct emitter](../../../../src/bootstrap/codegen/x64/memory.c) selects the instruction from the table.
The [code generator](../../../../src/bootstrap/codegen/x64/generate.c) records the address error handler in the [image](../../../../src/bootstrap/codegen/image.h).

## Tests

The [bootstrap tests](../../../../tests/bootstrap/atomics/operations.fpas) build the [raw memory program](../../../../tests/bootstrap/atomics/raw.fpas) with both compilers.
They check adjacent cells, wrapping addition, both compare-exchange outcomes and the evaluation order of named arguments.
The address tests include a null base and an overflowing sum that would each reach valid storage without the checks.
The [metadata test](../../../../tests/bootstrap/verifier_metadata.c) rejects invalid destinations, missing arguments, uninitialized registers and mismatched types.

Run the [bootstrap verification](bootstrap.md#verification-entry-points) on Windows and Linux.
To select the atomic tests, run `fpas test --filter Tests.Bootstrap.Atomics. tests/native/native-tests.fpasproj`.
