# Atomic operations in Stage 1

The [C11 snapshot](snapshot.md) contains the FPAS runtime that executes Stage 1.
When Stage 1 compiles a native program, it uses the [native atomic operations](../compiler/atomics.md).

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

The [SSA verifier](../../../../src/fpas/compiler/compiler/ssa/verify.fpas) checks the operands of the [atomic operations](../../../../src/fpas/compiler/compiler/ssa/opcodes.fpas).
The [C11 emitter](../../../../src/fpas/compiler/compiler/backend/c11/raw.fpas) selects a [helper](../../../../src/snapshot/support/atomics.h) for the cell width.
On Windows, the helpers use MSVC intrinsics and compiler barriers around naturally aligned loads and stores.
On Linux, they use the compiler's atomic built-ins.

## Tests

The [bootstrap tests](../../../../tests/bootstrap/atomics/operations.fpas) build the [raw memory program](../../../../tests/bootstrap/atomics/raw.fpas) with both stages.
They check adjacent cells, wrapping addition, both compare-exchange outcomes and the evaluation order of named arguments.
The address tests include a null base and an overflowing sum that would each reach valid storage without the checks.

Run the [bootstrap verification](bootstrap.md#verification-entry-points) on Windows and Linux.
To select the atomic tests, run `fpas test --filter Tests.Bootstrap.Atomics. tests/native/native-tests.fpasproj`.
