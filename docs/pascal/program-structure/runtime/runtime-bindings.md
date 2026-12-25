# Runtime routines and entry bindings

Use `@Runtime.Routine` on a top-level routine that works with raw values.
Add `@Runtime.Entry('name')` to override one default entry with a routine of the required signature.
The [native runtime ABI](runtime-abi.md) describes the entry routines that the emitter resolves.

## Routine contract

A runtime routine uses value parameters. Its registers and result contain a Boolean, an address, or a signed or unsigned integer of up to 64 bits.
It has no captures, nested routines, or contracts. The program entry point uses an ordinary routine.
The annotation takes no arguments.

The prologue copies parameters from the argument pointer into raw stack slots.
Runtime routines have no globals, closures, places, owners, or shadow frames.
A top-level constant uses a global slot even when its value is an integer.
Use a local constant or a [layout constant](../compiler/native-layout.md) inside a runtime routine.
A runtime routine can call another runtime routine directly or use a [native routine address](../compiler/compiler-ir.md#calls-to-native-routine-addresses) or `CALL_C`.
It can load constants, use raw storage, and perform checked integer arithmetic.
Right shift fills the high bits with zeros. The ABI stub extends narrow integers and Booleans to a full word.

| Opcode | Operation | Result |
| --- | --- | --- |
| 86 | `RAW_ABORT` | Terminate the process without unwinding managed frames |
| 95 | `RUNTIME_CALLBACK destination routine` | Store the routine's C ABI address in the destination |

Integer overflow, division by zero, a failed range check, and a missing return trigger the same failure path.
`fpn_raw_fail` writes `FP5101: Runtime routine failed` to stderr and exits with status 1.
The compiler rejects this operation in a contract or parallel graph. A graph node uses an ordinary routine.
See [raw memory](../compiler/compiler-ir.md#raw-memory), [C calls](../compiler/compiler-ir.md#c-calls-from-runtime-routines), and [callbacks](../compiler/compiler-ir.md#callbacks-into-runtime-routines).

## Entry bindings

The program can bind each entry once. The emitter selects the application
override or the SDK default before resolving calls and callback addresses.
The C bootstrap installs overrides in its [binding table](../../../../src/bootstrap/runtime/bindings.h). The [entry catalog](../../../../src/bootstrap/ir/runtime_entries.h) defines the IDs and validates their flags.

| Entry ID | Operation |
| --- | --- |
| 1–3 | Raw allocation, raw release, and process exit status |
| 4–7 | Attach or detach an owner, start release, or advance through a release |
| 8–11 | Initialize values, join values, read string length, or resolve a scalar span |
| 12–15 | Transfer host bytes, check task cancellation, validate a C float result, or box a number |
| 16–19 | Check a borrow conflict, end a borrow, unwind a frame's borrows, or register a borrow |
| 20–25 | Dispatch value, dictionary, place, intern, scope and frame operations |
| 26 | Read a field, length or tag |
| 27–28 | Dispatch host and task operations |
| 29–30 | Poll an active task or dispatch a numeric operation |
| 31–34 | Convert C strings, floats and pointers |
| 35–36 | Resolve C symbols and unload libraries |
| 37–39 | Dispatch debugger, process and managed address operations |

Unbound `raw_allocate`, `raw_free`, and `set_exit_code` use native primitives.
Application `ALLOC` and `FREE` instructions call the raw allocation bindings. The SDK runtime uses the platform allocator.
The compiler rejects cycles through bound allocation and release entries.

Entry 16 takes the active borrow chain and a read-only path descriptor. It returns true on a conflict.
Entries 17 and 18 take the active head slot. Entry 17 also takes the target borrow and reports whether it unlinked it.
Entry 18 also takes the departing frame and unlinks its prefix of the chain.
Entry 19 takes the active head slot, allocated borrow, path descriptor and owner frame. It initializes the borrow before replacing the head.

The SDK owns [managed allocation and reference counts](../compiler/native-heap.md).
Applications cannot override the count operations or replace the heap.
The SDK uses [direct counts](../compiler/native-ownership.md#direct-reference-operations) with its default entries.
When an application supplies runtime entries, the runtime uses [frame holds](../compiler/native-heap.md#frame-holds) from stack maps and initialized reference slots.
Use the [heap settings](../compiler/native-heap.md#heap-settings) to limit managed bytes or check the counts.

## Managed runtime services

`RUNTIME_SERVICE destination arguments service` is opcode 93. The destination is
`uint64`. Four consecutive `uint64` registers contain the service ID and
three operands. A nonzero service field records a known ID. The FPAS backend
calls the handler directly for these IDs and uses the dispatcher for zero.
The emitter accepts this operation in SDK runtime routines.

The [FPAS service dispatcher](../../../../src/fpas/runtime/native/runtime/abi/services.fpas)
connects routines in units that would otherwise import each other.
The caller roots live objects before an operation that can allocate or invoke
a release routine.

| ID | Operation |
| --- | --- |
| 1 | Allocate a managed object with the supplied kind, length, and payload size. |
| 4 | Copy a byte span to a managed string. |
| 14 | Poll the active task. |
| 19 | Query the active task's bound cancellation policy. |
| 26 | Return the empty option value. |
| 29 | Report a failure and unwind the active execution. |

Service 29 takes an optional prefix address and a message address as its
first two operands. Both strings end in NUL. Zero means an empty prefix.

## Managed entry bindings

Entry IDs 20 through 25 bind managed values, dictionaries, places,
interning, scopes, and frames. Each entry receives a heap address, a
`uint64` operation ID, and an address of argument words. Each returns a
`uint64` word. FPAS scope and place routines call application owner and
borrow bindings when present. Place operations 6 through 8 check a root,
check a borrow, and end a borrow, respectively.

Frame operations 1 and 2 receive a [profiler state address](../compiler/native-profiling.md).
Zero disables profiling. Operation 1 also receives a task flag after the state address.
Frame operation 9 takes the frame, slot array, and reference flags for [global roots](../compiler/native-globals.md).
The emitter sets the root count after each initializer.

Entry ID 26 reads a field, length, or tag after address resolution. It
receives an object address, an operation ID, and a field index.

Entry IDs 27 and 28 dispatch host imports and task operations. They use the
same signature as IDs 20 through 25. FPAS manages execution state, links
temporary strong references, invokes graph routines and task functions, and
switches task contexts. The [worker pool](native-execution.md#native-io-workers) runs blocking host requests.
The [resource tables](native-execution.md#native-resource-slots) resolve program resource tokens.

Entry ID 29 polls an active task. It receives the task address and a
boolean that selects the application cancellation callback if one is bound.

Entry ID 30 dispatches [numeric operations](../compiler/native-numerics.md#numeric-operations) with the managed entry signature.
It takes raw bits for `float16` and `float32` and cell addresses for 128-bit numbers and `decimal`. IDs 31 through 34 bind C string, `float32`, and pointer conversion.
The emitter binds these entries directly to the corresponding native imports.

Entry ID 35 resolves a dynamic C symbol. It takes the address of the process
library list head, the address of a file list, and a symbol name address.
It returns the symbol address. Entry ID 36 takes the list head address,
releases the loaded libraries, and returns false if any close fails.
See the [dynamic C library loader](../compiler/native-libraries.md).

Entry ID 37 binds the [native debugger](../compiler/native-debugger.md). It uses the managed
entry signature. Debug builds start the debug session through this entry.
Operation 1 returns the new state address. Operation 2 takes the state,
execution, and frame addresses. It returns 0 to resume, 1 to detach, or 2 to exit.
Operation 3 takes the state address and releases the session.
See [native execution services](native-execution.md) and [native numeric services](../compiler/native-numerics.md).

Entry ID 38 binds the [native process](native-process.md) with the managed entry
signature. Each operation takes its operands in the argument vector.

| Operation | Argument words | Result |
| --- | --- | --- |
| 1 | Argument count, argument vector address | Zero |
| 2 | Temporary frame address, root slot address | Managed argument array |
| 3 | None | Managed executable path |
| 4 | Requested exit status | Zero |
| 5 | Status | Ends the active execution |
| 6 | Failure storage, output scratch, prefix, message | Records a text failure and ends the active execution |
| 7 | Failure storage, output scratch, value, code, assertion layout address, assertion type | Records a managed failure and ends the active execution |

Entry ID 39 resolves a managed address. The arguments are the heap address
and value bits. The entry uses the shared address cache and checks the
heap address index on a cache miss. An invalid address reports a runtime failure.

## Tests

- [Calls between runtime routines](../../../../tests/fpas/runtime/raw-call.fpas)
- [Arithmetic overflow in a runtime routine](../../../../tests/fpas/runtime/raw-fail.fpas)
- [Raw release override](../../../../tests/fpas/runtime/raw-entry.fpas)
