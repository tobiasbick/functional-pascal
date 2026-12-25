# Native global values

## Selection

The FPAS backend marks [reachable routines](native-backend.md#reachable-routines)
and the global bindings they read, write, or borrow. A marked binding makes
its initializer reachable. The backend follows the initializer's dependencies
in the same pass.

An initializer that can have an effect, fail, or fail to return always runs.
The compiler can omit an unused binding when its initializer loads and returns
one Boolean, integer of up to 64 bits, or Float64 literal. The compiler checks
all declarations for [safe initialization order](../../language/basics/variables.md#top-level-initialization-order-fp3041)
before the backend selects slots.

The compiler also replaces reads of
[global constants](native-backend.md#global-constants). Such a global is then unused.

## Root frame

An executable with retained globals has a writable root frame, eight-byte value
slots, and reference flags. The x64 emitter assigns consecutive slots in the
original [compiler IR](compiler-ir.md) order. It uses this mapping for startup
stores and for each global access.

The FPAS runtime sets up the frame before the first initializer runs. The
entry code calls the initializers in order. It stores each result in its
slot and increases the root count before the next initializer can allocate
memory. ARC counts managed slots in this initialized part of the
frame.

Generated reads and writes access the slots directly. Each access checks
that the slot is initialized. Mutable globals have a task check if the
program can start parallel tasks. If the program can take a global place,
reads and writes check for an active exclusive borrow unless
[SSA borrow analysis](native-backend.md#scalar-ssa) excludes a conflict.

Shutdown releases owners before it clears the global root frame. The
operating system releases the value slots with the executable mapping.

## Source

- [FPAS global layout and x64 instructions](../../../../src/fpas/compiler/compiler/backend/x64/globals.fpas)
- [Global layout and x64 instructions](../../../../src/bootstrap/codegen/x64/globals.c)
- [ELF writer](../../../../src/bootstrap/codegen/elf/writer.c)
- [PE32+ writer](../../../../src/bootstrap/codegen/pe/writer.c)
- [Frame operations](../../../../src/fpas/runtime/native/runtime/frames.fpas)
- [Shared process cells](../../../../src/fpas/runtime/native/runtime/state.fpas)
- [Shutdown](../../../../src/fpas/runtime/native/runtime/process.fpas)
- [Global roots fixture](../../../../tests/fpas/runtime/global-roots.fpas)
