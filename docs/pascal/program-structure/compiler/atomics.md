# Atomic memory operations

Use [Std.Execution.Atomics](../../std/execution/atomics.md) to create and share typed references.
An [FPASM kernel](fpasm.md#atomic-cells) receives one of these references as a value parameter.
The runtime can also access an integer in storage that it manages directly.

## Raw memory

Import `Runtime.Memory` as `Mem`. Use an `Address` base and a `uint64` offset **in bytes**.
The suffix determines the payload type, alignment and access size.

| Suffix | Integer | Alignment and size |
| --- | --- | --- |
| `I32` | `int32` | 4 bytes |
| `U32` | `uint32` | 4 bytes |
| `I64` | `int64` | 8 bytes |
| `U64` | `uint64` | 8 bytes |

| Example with a 32-bit flag | Order and result |
| --- | --- |
| `Mem.AtomicLoadU32(Base, Offset)` | Acquire. Return the value. |
| `Mem.AtomicStoreU32(Base, Offset, Value)` | Release. Write the value. |
| `Mem.AtomicExchangeU32(Base, Offset, Value)` | Acquire-release. Write the value and return the previous value. |
| `Mem.AtomicCompareExchangeU32(Base, Offset, Expected, Desired)` | Return the old value. On equality, write `Desired` with acquire-release ordering. On mismatch, acquire without a write. No spurious failure. |
| `Mem.AtomicFetchAddU32(Base, Offset, Delta)` | Acquire-release. Return the old value. Add modulo 2³² or 2⁶⁴, including signed payloads. |
| `Mem.AtomicFence()` | Sequentially consistent fence. All these fences participate in one total order. |
| `Mem.CpuPause()` | Spin hint without synchronization, task scheduling or cancellation. |

Replace `U32` with the required suffix in the first five calls.
Use `fpas doc Runtime.Memory.AtomicCompareExchangeI64` to inspect a complete signature.
A function result can be discarded. The access still takes place.

### Caller obligations

- Reserve all bytes of the integer in live, writable storage. Keep its address stable until every user has finished.
- Initialize the integer before publication. Use one width and one signedness for the entire shared lifetime.
- Use only atomic operations on those bytes while shared. Keep ordinary loads, stores, clears and copies away from them.
- Join or otherwise synchronize with every user before reuse or release. A raw address does not retain an allocation.
- Keep pointers, managed references, array elements and unrelated fields out of the atomic word.

The emitter checks for a null base, unsigned overflow in `Base + Offset` and misalignment of the resulting address.
In an application a failed check reports `FP5101` at the call. A raw runtime routine uses the runtime failure path.
An address does not carry an allocation length. These checks cannot detect a dangling pointer, insufficient storage or an overlapping access.

## Scheduler notifications

[Independent threads](../runtime/native-execution.md#independent-task-scopes) wait on an OS event queue or a condition variable.
The [wakeup channel](../../../../src/fpas/runtime/native/runtime/tasks/wakeup.fpas) combines their registration with the generation.
The wakeup word contains a 62-bit generation and two registration bits.
Bit 0 marks the sole OS event waiter. Bit 1 records a possible condition wait.
A dispatcher claims the event wait by comparing the generation and setting bit 0 in one operation.
A concurrent condition registration alone causes a retry. A changed generation causes a new check for work.

A condition waiter holds the condition lock while it checks the generation, registers and enters the wait.
A notification advances the generation by adding four to the word and reads both previous bits in that operation.
With no registrations it needs no condition lock or OS packet.
For bit 0 it signals the OS queue. For bit 1 it takes the condition lock, clears the bit and wakes all waiters.
A timeout can leave the bit set until the next broadcast.
The dispatcher clears only bit 0 after the OS wait.

## Compiler path

1. The [operation catalog](../../../../src/fpas/compiler/compiler/source/units/atomics.fpas) supplies cell types, parameter names, result types, instruction names and SDK help.
   The semantic driver resolves calls and propagates effects through local calls, CPU variants and cached interfaces.
2. [Intrinsic lowering](../../../../src/fpas/compiler/compiler/lowering/expressions/intrinsics/atomics.fpas) evaluates arguments in source order and uses the resolved parameter order.
   `New` constructs a managed object with one untraced integer word. All other calls and the corresponding FPASM instructions use the same SSA operations.
3. The [SSA verifier](../../../../src/fpas/compiler/compiler/ssa/kernelcheck.fpas) checks operand counts, value roles and payload types.
   The [module verifier](../../../../src/fpas/compiler/compiler/ssa/moduleverify.fpas) checks the referenced descriptor and rejects ordinary field access.
4. The [x86-64 emitter](../../../../src/fpas/compiler/compiler/backend/x64/machine/atomics.fpas) selects the width from the verified payload.
   The [bootstrap](../build/bootstrap-atomics.md) implements the raw operations needed to build the runtime.

### Representation and lifetime

`KindAtomic` has a single component, `First`, which identifies the primitive payload.
The type key is `t(P)` where `P` is the primitive key.
For example, `t(p5)` identifies a signed 64-bit cell. The key survives prebuilt unit loading.
The reference is a traced value. Its payload starts at `Runtime.Layout.ObjectFields` in a naturally aligned heap object.
Only the low four bytes participate in a 32-bit access. Readers extend those bits according to the signedness.
The runtime traces no children in this word. An ordinary reference copy keeps the same storage alive.
The type has no record fields, owner release routine or copy-on-write update.
See [object layout](native-compiler.md#frame-and-object-layout) and [ownership](native-ownership.md).

### SSA and x86-64

Memory order belongs to the opcode. There is no ordering argument.
An access takes a traced cell or an untraced address and byte offset, then its integer operands.
A raw runtime graph cannot take a managed cell.
Reads, writes and fences form memory barriers for the optimizer.
A pause remains an observable instruction without a memory ordering guarantee.
Keep unused loads, failed comparisons and all retry steps in program order.

| SSA operation | Native operation |
| --- | --- |
| `AtomicLoad`, `AtomicStore` | Naturally aligned `MOV` with acquire or release semantics on x86-64 |
| `AtomicExchange` | Memory `XCHG` with implicit locking |
| `AtomicCompareExchange` | `LOCK CMPXCHG` with the expected and returned values in the accumulator |
| `AtomicFetchAdd` | `LOCK XADD` |
| `AtomicFence` | `MFENCE` |
| `CpuPause` | `PAUSE` |

The scheduler and [I/O workers](../runtime/native-execution.md) use the raw interface.
[Audio reservations](../../std/audio/session.md) use managed cells.
See the [tests](fpasm-tests.md) and [measurements](atomic-benchmarks.md).
