# Compiler IR

The FPAS compiler lowers checked units into an in-memory
[typed SSA module](native-compiler.md#compiler-ir) (`Compiler.Ssa.Program.Module`).
The C bootstrap verifies types, register flow, ownership, host calls, and graph
dependencies once before it passes the program to the native or C emitter.

The bootstrap uses `APPEND_ITEM` to build non-owning arrays in
`array.Generate` and `array.CreateFilled`. The destination and the input
array use the same private register. The callback receives only the index.
For owned elements, `array.Generate` moves each callback result into the array
with `APPEND_OWNED`. A synchronous call can borrow an element with `GET_INDEX`.

When the C bootstrap passes a program with graphs, it also supplies one flag
per function with an unresolved indirect call. The verifier propagates these
flags through the graph effect checks. They are frontend analysis results and
are not serialized into the IR image.

`RUN_GRAPH` takes the graph index, capture base, result base, and CPU percentage.
Zero selects the default budget. The native backend passes the percentage and
its compute eligibility flag to `fpn_run_graph`.

## Recursive type descriptors

A record or enum descriptor receives its index before the compiler resolves
its fields. A field can refer to an earlier or later descriptor, including
its own. Arrays, dictionaries, and payloads use the existing managed value
representation. The verifier follows links from each finite type to its containing
layouts. A record needs finite values for all fields. A sum needs one finite variant.
When a comparison needs field types, the emitter writes
descriptor indices so the runtime can follow the type of each stored value.

[Finite layout verification](../../../../src/bootstrap/ir/verify/layout/types.c) ·
[Verifier tests](../../../../tests/bootstrap/verifier_metadata.c) ·
[Recursive types in FPAS](../../language/types/recursive.md)

## Collection operations

| ID | Operation | Contract |
| --- | --- | --- |
| 12 | `GENERATE_PARALLEL destination item count` | Generate a non-owning array with a checked index callback and an `int64` count |
| 79 | `DICT_TRY_GET destination dictionary key` | Return an option of the dictionary value type from one lookup |
| 80 | `DICT_REMOVE destination dictionary key` | Return the same dictionary type with the key removed |
| 81 | `ARRAY_SLICE destination array start count` | Copy a bounded range into an array of the same type |
| 126 | `STRING_HASH destination string` | Compute the FNV-1a UTF-8 hash of a string into `uint64` without allocating |
| 127 | `STRING_FROM_UTF8 destination bytes start count` | Validate and copy a UTF-8 byte slice into `string` or `option of string` |

The operations in the table require non-owning collections. Dictionary keys use the
declared key type. `ARRAY_SLICE` uses `int64` bounds. The runtime validates
the zero-based start and element count before copying. `STRING_HASH` hashes
the raw UTF-8 payload of a string directly. `STRING_FROM_UTF8` validates
bounds and UTF-8 scalars before copying into one string allocation.

## Native emission

The module contains the program and SDK runtime routines. Each routine records
whether it is a raw runtime routine, whether it comes from the SDK runtime
sources, and its runtime entry binding when nonzero.

[Compiler.Output.Native](../../../../src/fpas/compiler/compiler/output/native.fpas)
passes the SSA module and the output path to the FPAS
[native backend](native-backend.md). The C bootstrap uses its own
[code generator](native-compiler.md#code-generator-srcbootstrapcodegen) only to
build Stage 1.

After verification, the FPAS backend optimizes and lowers each reachable
routine's [in-memory SSA graph](native-backend.md#scalar-ssa) to x64 machine
code. It copies machine code for archived runtime members directly.

The FPAS backend keeps the original indices in the global table and the
`GLOBAL_GET`, `GLOBAL_SET`, and `GLOBAL_PLACE` operands. Its
[slot map](native-globals.md#root-frame) assigns writable storage after verification.

- [Bootstrap work structures](../../../../src/bootstrap/codegen/work.h) and [reachable routines](../../../../src/bootstrap/codegen/bootstrap_reachability.c)
- [PE import and relocation structures](../../../../src/bootstrap/codegen/pe/work.h)
- [Section offsets](../../../../src/bootstrap/codegen/placement.c) and [bootstrap image placement](../../../../src/bootstrap/codegen/bootstrap_placement.c)
- [x86-64 fixups](../../../../src/bootstrap/codegen/x64/bootstrap_fixups.c)
- [PE import tables](../../../../src/bootstrap/codegen/pe/bootstrap_imports.c) and [COFF relocations](../../../../src/bootstrap/codegen/pe/bootstrap_relocations.c)
- [x86-64 ELF relocations](../../../../src/bootstrap/codegen/x64/elf_relocations.c)
- [glibc loader metadata](../../../../src/bootstrap/codegen/elf/glibc_loader.c)

## Escape analysis

After late optimization, [SSA escape analysis](../../../../src/fpas/compiler/compiler/ssa/passes/escape.fpas) finds which arguments each routine can retain.
It follows copies, edge arguments, stores, and loads until call summaries stabilize.
Indirect calls can retain every argument unless all definitions identify one closure target.
The [slot analysis](../../../../src/fpas/compiler/compiler/ssa/passes/mem2reg.fpas) excludes slots accessible through an address, owner, or graph.

Records, payload variants and small arrays can contain frame objects. Heap objects cannot contain frame references.
Managed field and element reads propagate escapes to the container except for fields of records from direct calls.
The callee treats the returned payload as escaping, so the caller can keep a field and reuse the [record storage](native-layout.md#caller-storage).
Both inputs to record updates and all closure captures must be safe for heap storage.
Call summaries allow nested containers in acyclic routines if all containers qualify and no tail transfer takes a traced input.

The [frame allocation pass](../../../../src/fpas/compiler/compiler/backend/x64/frames/objects.fpas) checks each object before it reserves space.
In a loop, the compiler can reuse that space if no alias of the previous object is live at the allocation.
For each local slot that can hold the object, the compiler follows every path from the allocation.
A read before a store or clear prevents reuse. The compiler also checks SSA values that load the object from a slot.

- [SSA escape analysis tests](../../../../tests/fpas/compiler/unit/ssaescape.fpas)
- [Loop slot tests](../../../../tests/fpas/compiler/unit/ssaloopslots.fpas)

## Raw memory

Primitive type 19 is `char`. It stores one Unicode scalar in an untraced word.
Type descriptors start at 20. `Runtime.Layout` publishes these IDs as `TypeChar`
and `FirstTypeDescriptor`.

Primitive type 18 is `address`. It is an untraced machine word. The image
accepts `address` as a value type and as an eight-byte constant. The compiler unit `Runtime.Memory` provides the
operations. `address` is not a source-language primitive name.

| Member | Contract |
| --- | --- |
| `Address` | The untraced address type |
| `NullAddress` | The zero address |
| `Allocate(Bytes: uint64): Address` | Return an uninitialized block of `Bytes`, aligned to at least eight bytes. Return `NullAddress` when `Bytes` is zero or allocation fails |
| `Free(Base: Address)` | Release one block from `Allocate`. `Free` of `NullAddress` does nothing |
| `Stack(Bytes: uint64): Address` | Reserve [untraced stack storage](#runtime-stack-storage) in a runtime routine |
| [Atomic operations](atomics.md#raw-memory) | Use aligned 32-bit or 64-bit cells for shared integer access. Use `AtomicFence` for a sequentially consistent fence and `CpuPause` for a spin hint |
| `LoadU64(Base: Address; Offset: uint64): uint64` | Read eight bytes at `Base + Offset` in native byte order |
| `StoreU64(Base: Address; Offset: uint64; Value: uint64)` | Write `Value` as eight bytes at `Base + Offset` in native byte order |
| `LoadU8(Base: Address; Offset: uint64): uint8` | Read one byte at `Base + Offset` |
| `StoreU8(Base: Address; Offset: uint64; Value: uint8)` | Write `Value` as one byte at `Base + Offset` |
| `LoadAddress(Base: Address; Offset: uint64): Address` | Read one address at `Base + Offset` in native byte order |
| `StoreAddress(Base: Address; Offset: uint64; Value: Address)` | Write `Value` as one address at `Base + Offset` in native byte order |
| `Zero(Base: Address; Bytes: uint64)` | Clear the specified writable byte span |
| `Copy(Destination: Address; Source: Address; Bytes: uint64)` | Copy bytes between two live, non-overlapping spans |
| `AddressBits(Value: Address): uint64` | Read the bits of an address as a word |
| `AddressFromBits(Bits: uint64): Address` | Interpret a word as an untraced address. The caller validates the address before use |
| `Text(Literal: string): Address` | Return the address of the read-only UTF-8 bytes of a nonempty string literal without NUL. A NUL byte follows the text |
| `Callback(Routine): Address` | Return the [C ABI address](#callbacks-into-runtime-routines) of a named runtime routine |

The caller keeps the block live. The caller rules out overflow. The caller
keeps each access inside the block. `LoadU64`, `StoreU64`, `LoadAddress`, and
`StoreAddress` require an eight-byte aligned address. `LoadU8` and `StoreU8`
access one byte. The verifier accepts the operation without a bounds or
alignment check.
Equality compares two addresses. The compiler rejects ordered comparison.

| ID | Operation | Contract |
| --- | --- | --- |
| 82 | `ALLOC destination bytes` | `destination` is `address`. `bytes` is `uint64` |
| 83 | `FREE address` | `address` is `address`. The instruction writes no register |
| 84 | `LOAD_U64 destination base offset` | `destination` and `offset` are `uint64`. `base` is `address` |
| 85 | `STORE_U64 base offset value` | `base` is `address`. `offset` and `value` are `uint64`. The instruction writes no register |
| 87 | `LOAD_U8 destination base offset` | `destination` is `uint8`. `base` is `address`. `offset` is `uint64` |
| 88 | `STORE_U8 base offset value` | `base` is `address`. `offset` is `uint64`. `value` is `uint8`. The instruction writes no register |
| 89 | `LOAD_ADDRESS destination base offset` | `destination` and `base` are `address`. `offset` is `uint64` |
| 90 | `STORE_ADDRESS base offset value` | `base` and `value` are `address`. `offset` is `uint64`. The instruction writes no register |
| 91 | `ZERO_MEMORY base bytes` | `base` is `address`. `bytes` is `uint64`. The instruction writes no register |
| 92 | `COPY_MEMORY destination source bytes` | `destination` and `source` are `address`. `bytes` is `uint64`. The instruction writes no register |
| 94 | `STATIC_TEXT destination text` | `destination` is `address`. `text` is the index of a nonempty string without NUL |

The native backend emits one `mov` for each load and store. A byte access
uses a byte `mov`. An address access uses the same eight-byte `mov` as
`LOAD_U64`. `ALLOC` and `FREE` call `fpn_raw_allocate` and `fpn_raw_free`
directly. `ZERO_MEMORY` uses `rep stosb`. `COPY_MEMORY` uses `rep movsb`. `STATIC_TEXT` loads
the address of the text in the string table of the image. Address bit conversions use
`CONVERT` between `address` and `uint64`. The compiler rejects memory
access in a contract and in a parallel graph.

The [raw memory fixture](../../../../tests/fpas/runtime/raw-memory.fpas) allocates
a block, reads and writes words, bytes, and addresses, and keeps a string live
across that work.

## Runtime routines

A routine descriptor has a 28-byte header followed by eight bytes per register.
Flag bit 0 marks a runtime routine. In FPAS images, bit 1 marks a definition from the SDK runtime.
In a program image, each [archive member](../build/runtime-archive.md) has a routine descriptor with its parameters and zero instructions.
The linker supplies the body from the selected archive.
Bits 8 through 15 select the entry ID. Zero selects a routine without an entry binding. IDs 1 through 47 require bit 0.

See [runtime routines and entry bindings](../runtime/runtime-bindings.md) for signatures, allowed operations, and failure behavior.

### C calls from runtime routines

An external routine marked `@Runtime.Routine` compiles to a runtime routine
whose body is one `CALL_C`. Its parameters and result use `boolean`,
`address`, or an integer from `int8` through `uint64`. The verifier rejects
`CALL_C` with another type in a runtime routine. It rejects `boolean` and
`address` in a C signature outside a runtime routine.

The emitter calls the function through a pointer slot that the platform
loader fills at program start. No library loads on demand and no
`fpn_symbol` lookup runs. The call passes each argument as a full word in the
platform C convention and normalizes a narrow result. A C `bool` result reads
as `uint8`. The System V emitter clears `AL` because raw calls pass no vector arguments.

- The ELF writer adds a dynamic symbol and a GOT slot for each function. The
  function must come from `libc.so.6`, `libm.so.6`, `libssl.so.3`, or
  `libcrypto.so.3`. Repeated references to the same library and symbol share one slot.
- The PE32+ writer builds the import directory in `.data`. The directory
  has one descriptor for each library file used by the runtime or program.

The library must list a file for the target system. Select the declarations
for each system with [target directives](../../language/basics/target-directives.md).

- [Load-time symbol bindings](../../../../src/bootstrap/codegen/platform_symbols.c)
- [PE32+ import directory](../../../../src/bootstrap/codegen/pe/imports.c)
- [PE32+ import interface](../../../../src/bootstrap/codegen/pe/imports.h)
- [COFF import resolution](../../../../src/bootstrap/codegen/pe/coff_imports.c)
- [x86-64 C calls from runtime routines](../../../../src/bootstrap/codegen/x64/raw_call.c)

The [runtime C call fixture](../../../../tests/fpas/runtime/raw-system.fpas) writes to
standard output with `write` or `WriteFile` from a runtime routine.

### Callbacks into runtime routines

Use `Runtime.Memory.Callback(Routine)` in a routine marked `@Runtime.Routine`.
Pass the name of an FPAS runtime routine in the same unit or use an imported unit alias.
The target takes raw value parameters.
Match their types and the result type to the C callback prototype.
Pass the returned `Address` to a runtime C binding that accepts the callback.

The verifier checks the destination type, the caller, and the target.
The emitter uses one C ABI stub per target. The address stays valid for the
life of the executable. The stub uses raw values and needs no managed allocation.
The [callback fixture](../../../../tests/fpas/runtime/raw-callback.fpas) calls
`qsort` with an FPAS comparison routine.

### Calls to native routine addresses

`INVOKE_NATIVE destination code arguments closure` is opcode 97.
`Runtime.Memory.Invoke` emits this instruction in a runtime routine. The
destination and closure bits use `uint64`. The code and argument vector
use `address`.

The code address uses the FPAS native ABI. The first parameter is a
borrowed vector of words. The second parameter contains the closure bits.
The caller supplies a matching entry address and roots all live managed
arguments. The emitter makes the indirect call in the platform convention.
The callback fixture checks both arguments and the result.

### Binary32 machine operations

`SSE32 destination left right operation` is opcode 96. It uses three untraced
`uint64` registers. Operation 0 returns MXCSR and ignores both input values.
Operations 2, 17, 18, and 19 use the low 32 bits for addition, subtraction,
multiplication, and division. The destination contains the zero-extended bits.
The caller checks the control word, the operands, and the result.

Use `Runtime.Memory.Sse32` from a runtime routine. Pass the operation as a
decimal literal. The [x86-64 emitter](../../../../src/bootstrap/codegen/x64/floats.c) writes
the machine instructions into the executable.

### Runtime stack storage

`RUNTIME_STACK destination bytes` is opcode 98. In a runtime routine,
`Runtime.Memory.Stack` returns the address of an uninitialized region
aligned to eight bytes. The size is an integer literal divisible by eight.
The verifier limits all reservations in a routine together to 16,384 bytes.
Each call gets its own storage. A site in a loop reuses its region until the
routine returns.

Initialize the bytes before reading them. Treat the address as borrowed
for the duration of the call. Keep managed values alive in a shadow frame or
through explicit strong references. The
[callback fixture](../../../../tests/fpas/runtime/raw-callback.fpas) checks
platform calls, page-sized storage, loop reuse, and recursive calls.

### Runtime image addresses

`RUNTIME_IMAGE destination kind bytes` is opcode 99. The destination is an
`Address`. The FPAS backend lowers the instruction in retained SDK runtime routines.

| Kind | Runtime.Memory member | Address |
| --- | --- | --- |
| 0 | `StaticStorage(Bytes)` | Zero-initialized storage at the call site |
| 1 | `Bindings()` | Read-only override flags with the bootstrap binding stride |
| 2 | `InheritedEnvironment()` | Current Linux environment vector or `NullAddress` on Windows |
| 3 | `CurrentFiber()` | Current Windows fiber on a thread that runs as a fiber |
| 4 | `ExecutionCells()` | [Task state](native-layout.md#heap-and-task-state) with the current execution, active task, and hook flag |

Static storage lasts for the process. Its size must be an integer literal
from 8 to 16,384, divisible by eight. The other kinds use zero bytes.
A raw storage word does not hold a strong reference to a managed object.
The [runtime conformance tests](../../../../tests/fpas/compiler/conformance/build/runtime.fpas)
check that the application emitter rejects this instruction.

### Task scope calls

`TASK_CALL destination first second operation` is opcode 100. `Std.Execution.Tasks`,
`Std.Execution.Threads` and `Std.Execution.Mailboxes` emit it through the intrinsic unit `Std.Execution.Native`.
`Std.Memory` emits operations 11 and 12 through `Std.Memory.Native`. The
emitter passes the operation literal and both operand words to `fpn_task_call` and stores the
returned word. For operation 0, the emitter can set bit 8 to enable CPU workers
or bit 10 to enable them inside an independent scope.
For operation 13, the emitter passes operation 14 in builds with a custom
runtime. The other operations use their literal values.

`RUN_BATCH destination work limit` is opcode 71. It runs a fixed array of zero-argument task functions. The emitter passes the array, admission limit, and a mode word to `fpn_run_batch`. Bit 0 marks a managed result element. Bits 8 and 10 select the CPU worker paths. For `GENERATE_PARALLEL`, bit 9 selects array generation and the operands are the callback and element count. Parallel graph dispatch also uses bits 8 and 10.

| Operation | Member | Operands | Result |
| --- | --- | --- | --- |
| 0 | `Open` | Body callable, limit | Outcome of the body |
| 1 | `Start` | Scope serial, callable | Task index |
| 2 | `State` | Scope serial, task index | 0 pending, 1 running, 2 finished, 3 cancelled |
| 3 | `Outcome` | Scope serial, task index | Outcome of a finished task |
| 4 | `Cancel` | Scope serial, task index | State before the request |
| 5 | `Wait` | Scope serial, task index | Final state |
| 6 | `OpenMailbox` | Capacity, reply array | Mailbox array |
| 7 | `Send` | Mailbox, value | 0 accepted, 2 closed |
| 8 | `Offer` | Mailbox, value | 0 accepted, 1 full, 2 closed |
| 9 | `Receive` | Mailbox, timeout in milliseconds | Next value or a reply |
| 10 | `Close` | Mailbox, mailbox | 0, or 2 if it was closed |
| 11 | `Weaken` | Array, same array | Weak cell for a one-element array, or the array unchanged |
| 12 | `Pin` | Weak cell, same cell | One-element strong array, or an empty array after clearing |
| 13 | `OpenIndependent` | Body callable, limit | Outcome of the body |
| 14 | Emitter only | Body callable, limit | Diagnostic for an unsupported independent scope |

The verifier rejects `TASK_CALL` operation numbers above 13, and `fpn_task_call` rejects unknown operation numbers at runtime.
The effect checker treats the instruction as a host operation, so parallel
initializers reject it. [Native task scopes](../runtime/native-execution.md#native-task-scopes)
and [native mailboxes](../runtime/native-execution.md#native-mailboxes) describe the runtime.

## Managed runtime services

Opcode 93 calls a service in the runtime image. Its third operand must be zero for dynamic dispatch or a defined
[service ID](../runtime/runtime-bindings.md#managed-runtime-services). The verifier rejects unknown IDs.

## C pointer descriptors

Type descriptor kind 11 contains the string index of an opaque C type name.
Kind 12 contains the type ID of the pointer target. A callable target
describes the C signature. Both payloads are one little-endian 32-bit word
after the kind.

Only kind 12 represents a value. The native backend stores that value in a
non-managed machine word. An option of this type uses the ordinary option
descriptor and a non-managed payload. It crosses the C boundary as one
pointer-width argument or result.

| ID | Operation | Contract |
| --- | --- | --- |
| 119 | `CALL_C_POINTER destination pointer argumentBase signature` | Call a pointer with the C ABI. The site signature describes the marshalled arguments, including any variadic arguments. |
| 120 | `C_PIN destination value` | Register a non-owning value with its type and return its context handle. |
| 121 | `C_RECALL destination handle` | Recover a live pinned value of the destination type. |
| 122 | `C_UNPIN handle` | Release the handle's strong reference. |
| 123 | `C_CALLBACK destination adapter signature` | Load an adapter's stable C ABI entry using the signature of the destination pointer. |
| 124 | `C_LIBRARY_HANDLE destination first second operation` | Open with a path, find with a handle and name, or close with a handle. |
| 125 | `C_SYMBOL destination import optional` | Resolve the import address. An optional lookup returns zero if it fails. |

The callback adapter receives an address to the arguments saved by its C
stub. It converts the arguments, calls the FPAS routine, and writes the
C result back to the stub. See [C callbacks and context](../../std/interop-c.md#callbacks-and-context).

For a C record or union passed by value, lowering supplies a raw address to
a temporary copy. An aggregate result uses a caller buffer. Its address
precedes the declared arguments in the argument window. The verifier checks
the address operands against the C signature. The x64 backend uses the
aggregate's calling classes to place its bytes and any hidden result pointer.

## Positional file imports

[File channels](../../std/io/fs/file.md#positional-access) use `IoError` on failure.
Offsets, counts and tokens use `uint64`.

| Import | Arguments | Success value |
| --- | --- | --- |
| `fs.share` | Borrowed file | Opaque token |
| `fs.read_at` | Token, offset, byte limit | Byte array |
| `fs.write_at` | Token, offset, byte array | Written count |

## Content digest imports

The version 1 host catalog defines these value-mode signatures.

| Import | Argument | Result |
| --- | --- | --- |
| `fs.digest` | `string` path | `result of (array of uint8, IoError)` |
| `bytes.digest` | `array of uint8` | `result of (array of uint8, IoError)` |

`bytes.digest_step` takes bytes, a snapshot and a final flag. It returns a 104-byte snapshot or a final digest.
Final digests include 40 bytes. The first eight bytes contain the
unsigned input byte length in little-endian order. The next 32 bytes contain
the SHA-256 digest in standard byte order. `fs.digest` reports file I/O errors.
Each import reports `IoError.Limit` if the input bit length exceeds `uint64`.

## TCP imports

The TCP host imports return `result` with `SocketError`. Acquisitions transfer
ownership of the returned listener or stream. Other socket operations borrow
their first argument. The runtime releases each owner with its matching
release import.

| Import | Arguments | Success value |
| --- | --- | --- |
| `tcp.listen` | Numeric IP string, port | `TcpListener` |
| `tcp.connect` | Numeric IP string, port, timeout | `TcpStream` |
| `tcp.accept` | Listener, timeout | `TcpStream` |
| `tcp.share_listener` / `tcp.shared_accept` | Listener / token and timeout | Token / owned `TcpStream` |
| `tcp.local_port` | Listener | Bound port |
| `tcp.read` | Stream, byte limit, timeout | Byte array |
| `tcp.write` | Stream, byte array, timeout | Accepted byte count |
| `tcp.shutdown_write` | Stream | Boolean |
| `tcp.share` | Stream | Borrowed token (`uint64`) |
| `tcp.shared_read`, `tcp.shared_write`, `tcp.shared_shutdown` | Token in place of stream | Same as the stream operation |
| `tcp.release_listener`, `tcp.release_stream` | Owned listener or stream | No return value |

Ports, lengths, and timeouts at the host boundary use `uint64`. See
[native network I/O](../runtime/native-tcp.md#host-operations) for the dispatcher and ownership.

## UDP imports

UDP host calls return `SocketError` on failure. A successful bind transfers
ownership. Port queries, sends, and receives borrow the first argument.

| Import | Arguments | Success value |
| --- | --- | --- |
| `udp.bind` | Numeric IP string, port | Owned `UdpSocket` |
| `udp.local_port` | Socket | Bound port |
| `udp.send` | Socket, destination IP string, port, bytes, timeout | Complete byte count |
| `udp.receive` | Socket, byte limit, timeout | Encoded datagram |
| `udp.share` | Socket | Borrowed token (`uint64`) |
| `udp.shared_send`, `udp.shared_receive` | Token in place of socket | Same as the socket operation |
| `udp.release` | Owned socket | No return value |

The datagram starts with a 60-byte header. Byte 0 is the truncation flag.
Bytes 1 and 2 hold the sender port in network order. Byte 3 holds the
length of the numeric sender address. Up to 56 ASCII bytes of address
text follow, with zero padding to the end of the header. The retained
payload starts at byte 60.

## TLS imports

TLS calls return `TlsError` on failure. Reads and writes borrow the stream.
Ports, counts and timeouts use `uint64`.

| Import | Arguments | Success value |
| --- | --- | --- |
| `tls.connect` | Numeric IP string, port, DNS name, timeout | Owned `TlsStream` |
| `tls.upgrade` | Owned TCP stream, DNS name, timeout | Owned `TlsStream` |
| `tls.accept` | Connected TCP stream, certificate selector, timeout | Owned `TlsStream` |
| `tls.share` | Borrowed stream | Opaque `uint64` token |
| `tls.shared_read` | Token, byte limit, timeout | Plaintext bytes |
| `tls.shared_write` | Token, plaintext bytes, timeout | Accepted byte count |
| `tls.read` | Stream, byte limit, timeout | Plaintext bytes |
| `tls.write` | Stream, plaintext bytes, timeout | Accepted byte count |
| `tls.release` | Owned stream | No return value |

The compiler treats TLS calls as effects. See [native TLS](../runtime/native-tls.md)
for dispatcher behavior and provider bindings.

## DNS import

`dns.resolve` takes a host string and a `uint64` timeout in milliseconds.
Zero selects the system timeout. The result is `result of (array of string, IoError)`.
Deadline expiry returns `IoError.Timeout`.
The native reply contains consecutive NUL-terminated numeric address strings.
The adapter validates the strings before constructing the array. The compiler
treats the operation as an effect.

## Secure random import

`crypto.random` takes a `uint64` count and returns
`result of (array of uint8, IoError)`. Success returns exactly the requested
byte count. The import reports `IoError.Limit` for an invalid buffer size or
a buffer reservation failure and `IoError.Other` for a generator failure.
The compiler treats the operation as an effect.

## Monotonic clock import

The version 1 host catalog provides `process.clock_ns` with no arguments
and result type `result of (uint64, IoError)`. On success, the value is a
timestamp in nanoseconds from an unspecified origin. An unavailable clock
or an out-of-range timestamp returns `IoError.Other`.

## Source

- [ir/program.c](../../../../src/bootstrap/ir/program.c)
- [ir/program.h](../../../../src/bootstrap/ir/program.h)
- [ir/type_names.c](../../../../src/bootstrap/ir/type_names.c)
- [ir/runtime_entries.h](../../../../src/bootstrap/ir/runtime_entries.h)
- [ir/verify/flow.c](../../../../src/bootstrap/ir/verify/flow.c)
- [ir/verify/flow.h](../../../../src/bootstrap/ir/verify/flow.h)
- [ir/verify/graph/effects.c](../../../../src/bootstrap/ir/verify/graph/effects.c)
- [ir/verify/graph/graphs.c](../../../../src/bootstrap/ir/verify/graph/graphs.c)
- [ir/verify/graph/graphs.h](../../../../src/bootstrap/ir/verify/graph/graphs.h)
- [ir/verify/instructions/collections.c](../../../../src/bootstrap/ir/verify/instructions/collections.c)
- [ir/verify/instructions/collections.h](../../../../src/bootstrap/ir/verify/instructions/collections.h)
- [ir/verify/instructions/instruction.c](../../../../src/bootstrap/ir/verify/instructions/instruction.c)
- [ir/verify/instructions/instruction.h](../../../../src/bootstrap/ir/verify/instructions/instruction.h)
- [ir/verify/instructions/links.c](../../../../src/bootstrap/ir/verify/instructions/links.c)
- [ir/verify/instructions/links.h](../../../../src/bootstrap/ir/verify/instructions/links.h)
- [ir/verify/instructions/runtime.c](../../../../src/bootstrap/ir/verify/instructions/runtime.c)
- [ir/verify/instructions/scalars.c](../../../../src/bootstrap/ir/verify/instructions/scalars.c)
- [ir/verify/instructions/scalars.h](../../../../src/bootstrap/ir/verify/instructions/scalars.h)
- [ir/verify/descriptors.c](../../../../src/bootstrap/ir/verify/descriptors.c)
- [ir/verify/layout/types.c](../../../../src/bootstrap/ir/verify/layout/types.c)
- [ir/verify/layout/types.h](../../../../src/bootstrap/ir/verify/layout/types.h)
- [ir/verify/ownership.c](../../../../src/bootstrap/ir/verify/ownership.c)
- [ir/verify/ownership.h](../../../../src/bootstrap/ir/verify/ownership.h)
- [ir/verify/places.c](../../../../src/bootstrap/ir/verify/places.c)
- [ir/verify/places.h](../../../../src/bootstrap/ir/verify/places.h)
- [ir/verify/verify.c](../../../../src/bootstrap/ir/verify/verify.c)
- [ir/verify/verify.h](../../../../src/bootstrap/ir/verify/verify.h)
- [Metadata verifier test](../../../../tests/bootstrap/verifier_metadata.c)
