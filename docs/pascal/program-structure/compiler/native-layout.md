# Frame and object layout

The x86-64 runtime uses `Runtime.Layout` constants for byte offsets and field widths.
A runtime routine loads these constants with `LOAD_CONST` and reads an aligned eight-byte field with `LoadU64`.
The [native compiler](native-compiler.md) uses these layouts for stack frames and managed values.

## Frame objects

The compiler places some records, variants, closures and small arrays in the owning frame's pinned slots.
The header and payload use the ordinary object layout. Bit 1 of a frame bitmap byte marks
the first word of the header. Bit 0 marks a reference word that always holds a reference.
Bit 2 (`FrameDirect`, value 4) marks a slot that owns a direct count while initialized.
The emitter clears the slot when it ends or moves the reference.
The runtime uses this bit for failure cleanup, weak promotion and the [count audit](native-heap.md#audit).

The [frame lookup](../../../../src/fpas/runtime/native/runtime/frames/objects.fpas) checks the active frame chain for header addresses.
The runtime finds payload references through the bitmap and [stack maps](native-backend.md#stack-maps).
When one SSA value controls the lifetime of a frame object, its fields can leave the map after the last use.
Frame objects have no heap hold or pending link.

An array literal with 1 to 16 elements can use frame storage if escape and loop checks pass.
The compiler rounds the payload size up to a whole stack word.
It uses the same [element widths](#object-kinds) as a heap array.
Each managed element has a reference slot. Empty arrays keep their shared representation.
The [small value test](../../../../tests/native/numerics/ssa_small.fpas) checks packed reads, reference lifetimes and escaping values under ARC stress.

## Caller storage

The [return analysis](../../../../src/fpas/compiler/compiler/backend/x64/frames/returns.fpas) checks each normal return in a routine without captures.
A return can use caller storage when its last instruction constructs the returned value.
The constructor can have at most eight fields. All fields must have value semantics.
Other branches can return an existing record, `option` or `result`, including the result of another call.
These branches return the original address. The caller keeps that address in its stack map while the value is live.
This rule also applies when a local object holds the returned value.
A field from a direct call can outlive the temporary wrapper. The callee already keeps the payload outside its frame.
For `Unwrap` on a copyable `result`, only the failure path creates a persistent wrapper for the panic report.
Records with a release routine use the ordinary path.

For a direct call, escape analysis checks that the result stays within the caller's lifetime.
It also checks that the next loop iteration cannot overwrite a live result.
If both checks pass, the caller reserves the header and fields in its frame.
The alternate entry takes their address in the closure argument register.
The ordinary entry clears this address. Both paths return the object address in `RAX`.
The caller owns the buffer on its stack. This also applies to direct calls from a worker.
Indirect calls, debug builds and application runtime overrides use the ordinary entry.

If one alternative holds a reference and the other holds a scalar, each has its own header and payload.
This keeps scalar bits out of the reference bitmap.
The caller clears reference fields before each call and keeps them live during the call, including callee cleanup.
The usual [stack map rules](native-backend.md#stack-maps) apply after the call.
The [return fixture](../../../../tests/native/numerics/ssa_returns.fpas) checks live payloads, fresh and forwarded records, escaping records and loop reuse under ARC stress.
It also keeps a string field in a global variable after the caller releases the temporary record.

## Register arguments

The [register analysis](../../../../src/fpas/compiler/compiler/backend/x64/frames/registers.fpas) checks direct calls after SSA optimization.
It selects routines without captures that take one or more machine integers, Booleans or characters by value.
The result must have one of these types or the routine must be a procedure.
All arguments must fit in the registers for the target.

| Target | Argument registers in order |
|---|---|
| Windows x86-64 | `RCX`, `RDX`, `R8`, `R9` |
| Linux x86-64 | `RDI`, `RSI`, `RDX`, `RCX`, `R8`, `R9` |

Instruction selection and frame layout use the same test for inline operations.
A leaf routine that has no slots or checked failures can skip the frame link when hooks are inactive.
The rule includes FPASM casts, comparisons and vector operations.
Checked span access, raw atomic address checks and calls still need the frame.

In serial release builds with default runtime entries, direct calls and [tail jumps](../../../../src/fpas/compiler/compiler/backend/x64/machine/frames/tailcalls.fpas) can use the register entry.
The caller skips the argument array. The ordinary entry still accepts an array for indirect calls.
It loads the first argument last because the first register holds the array address.
Both entries use the same body and return a value in `RAX`.
The register entry uses the same offset table as [caller storage](#caller-storage).
The result type determines which entry a routine can have.

For integer leaves and direct recursion, the allocator can keep a 64-bit result in the first argument register.
It works back from a return or the first argument of a call through adjacent arithmetic and bitwise operations.
Each result must have its last use in the next instruction. For a subtraction, only the left operand can share the destination.
If the body calls only itself and preserves `R8` and `R9`, recursive calls can pass the execution pointer and hook state in these registers.
The external entry loads both values. The code reloads them after each runtime hook.
With hooks off, a routine that already tested its [early return](native-backend.md#stack-maps) can jump to the other block after it links the frame.
This requires callee-saved arguments and an edge without moves.

The [native tests](../../../../tests/native/numerics/registercalls.fpas) use a [call fixture](../../../../tests/native/numerics/ssa_register_calls.fpas) with four and six arguments.
They check tail jumps, indirect calls and arguments that stay live across a call.
The [profile checks](../../../../tests/native/numerics/callprofile.fpas) count routine entries with runtime hooks and ARC checks active.

## Partial inlining

A direct recursive call can test the [early return](native-backend.md#stack-maps) at the call site.
The routine must preserve the execution pointer and hook state in `R8` and `R9`.
The entry must compare its only integer argument with a constant.
One branch must return the argument or a constant without other work.
If the test succeeds and both tasks and hooks are inactive, the caller puts the result in `RAX` and skips the call.
Otherwise, the call enters the prologue. With hooks active, the original body runs and the profiler counts each call.

The [SSA analysis](../../../../src/fpas/compiler/compiler/ssa/passes/recursiveinline.fpas) can prove that a later call needs a result from the first call.
The routine must have a guard, a base return and one straight-line recursive block.
It must use only integer operations and calls to itself. It cannot access mutable state.

Let the first call be `F(g(x))`. Each later argument must apply the same change `g` one or more times.
For example, subtracting six equals three steps of two. Dividing a positive integer by nine equals two divisions by three.
The analysis checks that each step approaches the base range without wrapping.
If any call fails these checks, all calls keep their normal evaluation order.

The first call computes its result at run time. The caller shifts the earlier results up one register and copies `RAX` to `XMM1`.
The private call path can use `XMM1` through `XMM5`. The scalar prologue uses only `XMM0`.
A later call still tests its argument against the original base condition.
Inside the base range it returns the argument or the base constant.
Outside that range, all intermediate inputs had to enter the recursive block. The matching register therefore contains a completed result.
The compiler stores no table of function results. Arithmetic checks and the original frame chain remain active.
Debugging, active tasks and runtime hooks preserve the original calls.
See the [FPAS and FPASM benchmark](../cli/benchmarks.md#recursive-fibonacci) for a pair of source programs.

The [SSA tests](../../../../tests/fpas/compiler/unit/ssarecursiveinline.fpas) check both directions, reversed branches and rejected inputs.
The [native tests](../../../../tests/native/numerics/earlyreturn.fpas) check [recursive functions](../../../../tests/native/numerics/ssa_early_return.fpas) with signed and unsigned arguments.
They verify return values, side effects, overflow traces and call counts.

## Cursor state

The [collection intrinsics](../../../../src/fpas/compiler/compiler/lowering/expressions/intrinsics/collectionintrinsics.fpas)
specialize the private store and load routines in
[Std.Collections.Iterators](../../std/collections/iterators.md#choosing-a-reader).
The managed record starts with the concrete state layout ID plus one. The second word holds the state, with its strong
reference bit derived from the typed input register. The reader checks the key
before loading that word. Keys are local to the compiled program.

## Frames, objects, and owners

| Constant | Bytes | Meaning |
| --- | --- | --- |
| `WordSize` | 8 | Native pointer |
| `FrameSize` | 104 | `FpnFrame` |
| `FrameLayoutSize` | 40 | `FpnFrameLayout` |
| `ObjectHeader` | 80 | Object header before its fields |
| `OwnerSize` | 56 | `FpnOwner` |

| Constant | Offset | Width | Field |
| --- | --- | --- | --- |
| `FramePrevious` | 0 | 8 | `previous` |
| `FrameSlots` | 8 | 8 | `slots` |
| `FrameReferences` | 16 | 8 | `references` |
| `FrameCount` | 24 | 4 | `count` |
| `FrameSafepoint` | 28 | 4 | `safepoint` |
| `FrameOwners` | 32 | 8 | `owners` |
| `FrameScoped` | 40 | 8 | `scoped` |
| `FrameDiscarded` | 48 | 8 | `discarded` |
| `FrameReleasing` | 56 | 8 | `releasing` |
| `FrameReturning` | 64 | 8 | `returning` |
| `FrameLayout` | 72 | 8 | `layout` |
| `FrameInstruction` | 80 | 4 | `instruction` |
| `FrameDebugLine` | 84 | 4 | `debug_line` |
| `FrameDebugId` | 88 | 8 | `debug_id` |
| `FrameDebugFile` | 96 | 8 | `debug_file` |

| Constant | Offset | Width | Field |
| --- | --- | --- | --- |
| `FrameLayoutCount` | 0 | 4 | `count` |
| `FrameLayoutCaptures` | 4 | 4 | `captures` |
| `FrameLayoutParameters` | 8 | 4 | `parameters` |
| `FrameLayoutTraceCount` | 12 | 4 | `trace_count` |
| `FrameLayoutName` | 16 | 4 | `name_offset` |
| `FrameLayoutDebugCount` | 20 | 4 | `debug_count` |
| `FrameLayoutSafepoints` | 24 | 4 | `safepoints` |
| `FrameLayoutMaps` | 28 | 4 | `maps` |
| `FrameLayoutCode` | 32 | 4 | `code_offset` |
| `FrameLayoutPcTable` | 36 | 4 | `pc_table` |

| Constant | Offset | Width | Field |
| --- | --- | --- | --- |
| `ObjectAux` | 0 | 8 | `aux` |
| `ObjectBytes` | 8 | 8 | `bytes` |
| `ObjectLength` | 16 | 8 | `length` |
| `ObjectReferences` | 24 | 8 | `references` |
| `ObjectRoutine` | 32 | 8 | `routine` |
| `ObjectKind` | 40 | 4 | `kind` |
| `ObjectTag` | 44 | 4 | `tag` |
| `ObjectNativeCode` | 48 | 4 | `native_code` |
| `ObjectState` | 52 | 1 | `state` |
| `ObjectOwned` | 53 | 1 | `owned` |
| `ObjectWeak` | 54 | 1 | `weak` |
| `ObjectExclusive` | 55 | 1 | `exclusive` |
| `ObjectStrong` | 56 | 8 | `strong` |
| `ObjectPending` | 64 | 8 | `pending` |
| `ObjectDrops` | 72 | 8 | `drops` |
| `ObjectFields` | 80 | 8 | `fields` |

`ObjectState` is 0 for a stable object, 1 for pending drops and 2 for an object with fields to publish.
[Cycle detection](native-heap.md#cycles) uses states 3 and 4 for trial nodes and survivors.
State 5 marks a pending drop from a released direct parent.
Bit 0 of `ObjectWeak` identifies a weak cell. Bit 1 identifies an observed target.
Bit 0 of `ObjectExclusive` permits a consuming update. Bit 1 records that all incoming references have counts.
In a nonempty mailbox, `ObjectAux` links the next candidate. `ObjectRoutine` points to the link that refers to this table.
The [counts](native-heap.md#reference-counts) include construction holds and pending drops until the next commit.

| Constant | Offset | Width | Field |
| --- | --- | --- | --- |
| `OwnerFields` | 0 | 8 | `fields` |
| `OwnerOlder` | 8 | 8 | `older` |
| `OwnerLink` | 16 | 8 | `link` |
| `OwnerScopePrevious` | 24 | 8 | `scope_previous` |
| `OwnerReleaseParent` | 32 | 8 | `release_parent` |
| `OwnerScopeSlot` | 40 | 8 | `scope_slot` |
| `OwnerReleaseFields` | 48 | 8 | `release_fields` |

## Object kinds

The [string routines](../../../../src/fpas/runtime/native/runtime/values.fpas) reuse two aligned words in each string header.
`ObjectRoutine` stores the scalar count. Zero means empty or not counted yet.
A string has no outgoing references.
For strings up to 4,294,967,295 bytes, `ObjectAux` holds the last scalar index in the high 32 bits and its byte offset in the low 32 bits.
The x86-64 runtime reads and writes this pair as one aligned word. Concurrent readers can replace the hint without changing the text.
Longer strings use the full byte length and skip the hint.

The runtime reads the kind from `ObjectKind`.

Records, variants and closures use `ObjectReferences` to identify fields with managed values.
For an owned object, `OwnerFields` identifies the fields to release.
Each mask uses the same representation. Zero selects no fields.
For up to 64 fields, bit `i` of the mask selects field `i`.
For more fields, a nonzero mask points to an immutable bitmap in the executable.
Bit `i mod 8` of byte `i div 8` selects field `i`.

The [native emitter](../../../../src/fpas/compiler/compiler/backend/x64/fieldmasks.fpas) puts a jump before each bitmap.
The [C11 emitter](../../../../src/fpas/compiler/compiler/backend/c11/objects.fpas) writes wide masks as static arrays.
The [runtime reader](../../../../src/fpas/runtime/native/runtime/fieldmasks.fpas) uses the object length to select the representation.
Each copy shares the bitmap for the lifetime of the program.
The [field tests](../../../../tests/bootstrap/fieldmasks.fpas) check both stages, resource cleanup, captured references and cached unit relocations.

For `KindDict`, `ObjectLength` counts logical words in insertion order, two per entry.
Tag bits 0 and 1 mark reference keys and values. The remaining bits store the type ID for `float16`, `float32` or `float64` keys.
For all other key types, the remaining bits are zero.
The low 32 bits of `ObjectNativeCode` identify the storage layout.
An even value gives the word offset of the flat key index. Zero means no index.
An odd value gives the physical word count of a [snapshot](native-compiler.md#runtime-collections), from 3 to 33.
The first word refers to a flat dictionary. Each remaining pair holds a logical value slot and its replacement.

The element type determines the layout of every native array. The length counts elements.
The tag stores the primitive storage type ID for compact arrays. The reference mask stays zero.

| Element | Bytes per element |
| --- | --- |
| `boolean`, `int8`, `uint8` | 1 |
| `int16`, `uint16`, `float16` | 2 |
| `int32`, `uint32`, `char`, `float32` | 4 |
| Other values and references | 8 |

Reads sign-extend signed integers. Narrow floats retain their exact bits.
A read of `float16` or `float32` zero-extends the bits to one word. It requires no allocation.
Slices, snapshots, worker results and calls preserve the layout. Host I/O uses contiguous byte spans.

| Constant | Value | Kind |
| --- | --- | --- |
| `KindString` | 0 | string |
| `KindArray` | 1 | array |
| `KindRecord` | 2 | record |
| `KindClosure` | 3 | closure |
| `KindVariant` | 4 | variant |
| `KindReferenceArray` | 5 | reference array |
| `KindFile` | 6 | file |
| `KindDict` | 7 | dictionary |
| `KindPlace` | 8 | place |
| `KindBorrow` | 9 | borrow |
| `KindNumber` | 10 | number |

A [shared integer cell](atomics.md#representation-and-lifetime) uses a heap record with one untraced word at `ObjectFields`.
The compiler uses a dedicated type descriptor to prevent ordinary record access and replacement.

## Borrows

The runtime walks the active borrow chain for each execution, including suspended tasks.
A borrow can point to an older borrow in a frame or on the heap. The runtime follows
these links explicitly because ordinary heap reference masks only describe heap objects.

A resolved borrow path supplies the root slot, selector slots, selector count,
and optional parent borrow. An active borrow stores the root and owner frame
with its authority and previous links. Only the two links are managed references.

| Constant | Value | Meaning |
| --- | --- | --- |
| `BorrowPathRoot` | 0 | Byte offset of the root slot address |
| `BorrowPathSlots` | 8 | Byte offset of the selector array address |
| `BorrowPathCount` | 16 | Byte offset of the selector count |
| `BorrowPathAuthority` | 24 | Byte offset of the parent borrow address |
| `BorrowRoot` | 0 | Word index of the root slot address |
| `BorrowAuthority` | 1 | Word index of the parent borrow address |
| `BorrowPrevious` | 2 | Word index of the previous borrow address |
| `BorrowOwnerFrame` | 3 | Word index of the owner frame address |
| `BorrowSlots` | 4 | Word index of the first resolved selector |
| `BorrowActiveTag` | 1 | Object tag for an active borrow |
| `BorrowIsolatedTag` | 2 | Active borrow responsible for a private root copy |

## Heap and task state

The heap state is one `HeapStateSize` block. The [native heap](native-heap.md)
describes how ARC uses it.

| Constant | Offset | Width | Field |
| --- | --- | --- | --- |
| `HeapObjects` | 0 | 8 | Allocator with page lists and large objects |
| `HeapPending` | 8 | 8 | Pending transfers |
| `HeapLive` | 16 | 8 | Live bytes |
| `HeapPeak` | 24 | 8 | Peak live bytes |
| `HeapAcquired` | 32 | 8 | Objects that published fields in the last commit |
| `HeapReleased` | 40 | 8 | Objects freed in the last commit |
| `HeapBuckets` | 48 | 8 | Large-object index buckets |
| `HeapCapacity` | 56 | 8 | Index bucket count |
| `HeapIndexed` | 64 | 8 | Indexed large objects |
| `HeapUsed` | 72 | 8 | Used index buckets |
| `HeapThreshold` | 80 | 8 | Live bytes that trigger the next commit |
| `HeapCommits` | 88 | 8 | Completed transfers |
| `HeapRootVisits` | 96 | 8 | Frame slot visits |
| `HeapStress` | 104 | 1 | Stress mode |
| `HeapAudit` | 105 | 1 | Check counts and allocated bytes |
| `HeapRootMode` | 106 | 1 | Acquire (0), defer (1) or audit (2) |
| `HeapLookupCache` | 112 | 8,192 | Address lookup cache with `HeapCacheSize` entries |
| `HeapCandidates` | 8304 | 8 | Non-owning list of nonempty mailbox tables |
| `HeapLimit` | 8312 | 8 | Live-heap limit, or 0 without a limit |
| `HeapWeak` | 8320 | 8 | Weak-cell list |
| `HeapDead` | 8328 | 8 | Objects with no strong reference |
| `HeapRecovered` | 8336 | 8 | Recovered reuse permissions |
| `HeapReused` | 8344 | 8 | Constructors that reused an allocation |
| `HeapSettles` | 8352 | 8 | Local count transfers |
| `HeapSettleNs` | 8360 | 8 | Profiled time in local transfers, in nanoseconds |

`HeapStateSize` is 8,368 bytes. `ArcBatchBytes` is 4,194,304 bytes.

The task state holds the current execution and the conditions that make an
inline frame entry call `fpn_enter_hook`.

| Constant | Offset | Width | Field |
| --- | --- | --- | --- |
| `TaskStateCurrent` | 0 | 8 | Current execution |
| `TaskStateActive` | 8 | 8 | Task on the current stack, or 0 for the process root |
| `TaskStateHooks` | 16 | 8 | Nonzero while the runtime entry and exit hooks are on |
| `TaskStateLastError` | 24 | 8 | Saved `errno` or `GetLastError` value from `@C.SaveError` |
| `TaskStateForeignDepth` | 32 | 8 | Number of active C calls on the current thread |
| `TaskStateCallbackDepth` | 40 | 8 | Number of managed callbacks on the current thread |
| `TaskStateThread` | 48 | 8 | Identity of the process entry thread |
| `TaskStateSimd` | 56 | 8 | Cached [CPU features](native-vector-loops.md#runtime-cpu-selection). Zero requests a probe, 1 forces scalar loops, 2 selects SSE2. Optional bits start at bit 2. |

`TaskStateSize` is 64 bytes. In serial release builds, the [tail call window](native-backend.md#machine-code-stage)
can follow these bytes. Each argument occupies one word. Runtime archive storage
starts after the window.

## C layout

The [C layout model](../../../../src/fpas/compiler/compiler/image/foreign/layout.fpas)
computes the size, alignment, member offsets, and calling classes of
C-compatible records and unions. The native backend uses those classes
when it places arguments and results in C calls and callback stubs.

The [wasm32 layout tests](../../../../tests/fpas/compiler/unit/wasmlayout.fpas) check 4-byte C pointers, 8-byte FPAS slots and aggregate classes.
A record that contains one scalar of the same size passes directly under the [WebAssembly C ABI](https://github.com/WebAssembly/tool-conventions/blob/main/BasicCABI.md).
Larger aggregates use a copy for an argument and caller storage for a result.
The [browser adapter](web.md) uses this convention for its point callback.

[C memory lowering](../../../../src/fpas/compiler/compiler/lowering/expressions/intrinsics/foreign/memory.fpas)
emits allocation, address, load, and store operations.
[Marshalling](../../../../src/fpas/compiler/compiler/lowering/expressions/intrinsics/foreign/marshal.fpas)
copies fields and elements at their C byte offsets.
[Scalar conversions](../../../../src/fpas/compiler/compiler/lowering/expressions/intrinsics/foreign/values.fpas)
select scalar carrier types and validate Boolean, enum, and string values from C.
The [pin registry](../../../../src/fpas/runtime/native/runtime/foreign/pins.fpas) stores each live C context handle in a mutex-protected, generation-tagged slot table with `O(1)` lookup and removal.
`Arc.VisitRoots` acquires that pin mutex while traversing traced roots.
The registry never triggers safepoints or managed failures under its lock.
See [Std.Interop.C](../../std/interop-c.md) for the public interface.

## Source and tests

The [shared layout constants](../../../../src/fpas/compiler/compiler/source/target/layout.fpas) define sizes and offsets for the compiler and runtime.
The [ARC implementation](../../../../src/fpas/runtime/native/runtime/arc.fpas) tracks roots and allocation state.
The [layout fixture](../../../../tests/fpas/runtime/layout.fpas) checks the published constants.
The [frame fixture](../../../../tests/fpas/runtime/frame-holds.fpas) checks reference lifetimes at calls.
