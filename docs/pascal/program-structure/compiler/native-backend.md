# Native backend

Stage 1 and the published compiler use the FPAS backend to turn verified IR into x86-64 executables.
The [C11 snapshot](../build/snapshot.md) supplies Stage 1. See [native targets](../projects/native-targets.md) for supported platforms and porting steps.

[Compiler.Output.Native](../../../../src/fpas/compiler/compiler/output/native.fpas)
passes the program IR to the executable writer. The writer links reachable members from the selected [runtime archive](../build/runtime-archive.md).

1. Verify the [in-memory SSA program](#program-model) and its runtime entries.
2. Select the [reachable routines](#reachable-routines) and lower them through the [machine code stage](#machine-code-stage).
3. [Link](#linking) intra-image references, write the loader tables, and assemble the PE32+ or ELF executable.
4. [Write the executable](#executable-output) to its new path.

## Byte buffers

A buffer holds up to 256 MiB. Eight spare bytes allow a full word read at the last byte.
If an append fails, the buffer records the failure and keeps its contents.
`Buffer.Snapshot` uses [`Runtime.Memory.CopyBytes`](compiler-ir.md#raw-memory) to copy the written bytes into a managed array for the runtime archive or a unit object.
An empty buffer returns an empty array without reading its data address.
If output or fixups reach the limit, the diagnostic gives the buffer name, size, and limit.

- [Growable byte buffers](../../../../src/fpas/compiler/compiler/backend/code/buffer.fpas)
- [Byte reads, writes, comparison, and FNV-1a hashing](../../../../src/fpas/compiler/compiler/backend/code/bytes.fpas)
- [Emitter tests](../../../../tests/native/toolchain/emitter.fpas) and [byte order and capacity checks](../../../../tests/native/toolchain/emitter_probe.fpas)

## Program model

The frontend lowers each routine to a block-parameter SSA graph with source traces and optional debug bindings.
The `Compiler.Ssa.Program.Module` tables hold strings, constants, types, globals, host imports, C imports, and execution graphs.

- [In-memory SSA program model](../../../../src/fpas/compiler/compiler/ssa/program.fpas)
- [Routine queries and metadata](../../../../src/fpas/compiler/compiler/backend/routines.fpas)
- [Type identifiers and descriptors](../../../../src/fpas/compiler/compiler/backend/types.fpas)
- [Value layouts](../../../../src/fpas/compiler/compiler/backend/types/layouts.fpas) for native and WebAssembly output. Both targets use the same type IDs, field order and relative name references.
- [Comparison modes for native types](../../../../src/fpas/compiler/compiler/backend/comparisons.fpas)

## IR verification

The verifier compares each routine signature with its SSA inputs and return type.
It checks the entry routine, globals, SSA instructions, and references to module tables.
For each [runtime stack region](compiler-ir.md#runtime-stack-storage), it checks that the offset and size are multiples of eight.
The offset from the window base must be at least the region size and at most the routine's reserved byte count.
Each runtime entry can have one SDK default and one application override.
If an application overrides a heap entry, it must override the whole group.
The verifier follows calls and callbacks from each bound raw allocator entry to detect cycles.
Before frame layout, the compiler [checks ownership transfers](native-ownership.md) on the final graph.

- [Module and SSA verification](../../../../src/fpas/compiler/compiler/ssa/moduleverify.fpas)
- [Runtime entry checks](../../../../src/fpas/compiler/compiler/backend/verify/entries.fpas)
- [Module verification tests](../../../../tests/fpas/compiler/unit/ssamoduleverify.fpas)

## Reachable routines

The program entry, required global initializers, and the active debugger session
are roots. Calls, closures, release routines, and reachable graph nodes select
more routines. Global reads, writes, and places select [global bindings](native-globals.md#selection)
and their initializers. The backend emits graph descriptors for reachable graphs.
The [graph emitter](../../../../src/fpas/compiler/compiler/backend/x64/tasks.fpas)
checks each CPU graph's direct call chain before enabling the worker path.

Calls and addresses from x64 lowering select runtime routines and ABI adapters.
The backend processes new references until the queue is empty.

- [Routine selection](../../../../src/fpas/compiler/compiler/backend/reachability.fpas)

## Native symbol trace

With [JSON Lines progress](../cli/cli-progress.md), the backend reports emitted routines,
initialized global slots, and loader imports. The report includes program and
SDK runtime routines.

- [Native symbol trace](../../../../src/fpas/compiler/compiler/backend/trace.fpas)

## Runtime archive

The [runtime archive](../build/runtime-archive.md) supplies native code and symbolic references for each SDK runtime routine.
The linker follows these references as it emits members. Application overrides also apply to calls from archive members.
Development builds also reuse [unit objects](../build/unit-objects.md) from local `.fpunit` packages and the prebuilt `std/std.fplib` archive.

## Code state

The code state holds the output buffer, routine offsets, fixups, ABI adapters,
and platform bindings for one executable. The global slot map and graph offsets
keep the verified IR indices.

- [Code state and byte emission](../../../../src/fpas/compiler/compiler/backend/code.fpas)

## Runtime imports

The emitter checks the result type, parameter types, and parameter modes before
it binds a runtime routine to an ABI name. A call uses a relative reference
to the adapter. The adapter copies the platform ABI arguments into the routine's word vector.

- [Runtime adapter names and signatures](../../../../src/fpas/compiler/compiler/backend/bindings/imports.fpas)
- [Runtime ABI binding and signature checks](../../../../src/fpas/compiler/compiler/backend/x64/bindings.fpas)

## Platform symbols

A platform symbol is a C symbol that a `@Runtime.Routine` binding loads when
the program starts. The linker gives each one a loader slot.

- [Load-time C bindings](../../../../src/fpas/compiler/compiler/backend/code/platform.fpas)

## Host operations

The backend resolves each host import to its operation ID and SDK handler.
Local calls use the selected handler directly. The dispatcher registers each
worker handler before it submits the request. A resource acquisition also
registers its release handler. An application override receives calls through the selected
host entry. An alternate SDK can supply the general entry without the direct adapters.

- [Host operation table](../../../../src/fpas/compiler/compiler/backend/bindings/hostoperations.fpas)

## x64 lowering

The compiler emits machine code for each reachable routine using the runtime's [frame and object layout](native-layout.md).

The optimizer takes the bodies of reachable application routines.
The code state keeps their signatures, trace data and any bodies the linker can still request.
After inlining, the compiler releases the earlier graphs before it analyzes borrows and exclusive updates across routines.

Equality and membership compare `float16`, `float32` and `float64` fields by numeric value.
Positive and negative zero compare equal. The compiler shares type layouts
between assertions, compound comparisons, and dictionary key hashing.

- [Routine lowering driver](../../../../src/fpas/compiler/compiler/backend/x64/generate.fpas)
- [x86-64 instruction encoding and C calling conventions](../../../../src/fpas/compiler/compiler/backend/x64/encoding.fpas)
- [Frames and calls](../../../../src/fpas/compiler/compiler/backend/x64/frames.fpas)
- [Integer instruction selection](native-integers.md) and [width checks](../../../../src/fpas/compiler/compiler/backend/x64/machine/integer.fpas)
- [Shared failure stubs](../../../../src/fpas/compiler/compiler/backend/x64/errorstubs.fpas)
- [Binary floating-point operations](../../../../src/fpas/compiler/compiler/backend/x64/machine/floats.fpas)
- [Raw memory operations](../../../../src/fpas/compiler/compiler/backend/x64/raw.fpas)
- [Globals](../../../../src/fpas/compiler/compiler/backend/x64/globals.fpas)
- [C calls](../../../../src/fpas/compiler/compiler/backend/x64/foreign.fpas)
- [Graphs and task operations](../../../../src/fpas/compiler/compiler/backend/x64/tasks.fpas)
- [Assertion values](../../../../src/fpas/compiler/compiler/backend/x64/assertions.fpas)
- [Runtime entry stubs](../../../../src/fpas/compiler/compiler/backend/x64/stubs.fpas)
- [C argument placement](../../../../src/fpas/compiler/compiler/backend/x64/ccalling.fpas)

### Scalar SSA

The [intrinsic pass](../../../../src/fpas/compiler/compiler/ssa/passes/intrinsics.fpas) recognizes resolved SDK specializations and checks the [word signature](../../../../src/fpas/compiler/compiler/ssa/word.fpas). The [FPASM verifier](fpasm.md#compiler-sources) shares the integer operations with separate span and vector checks.
The [frontend](../build/compiler-source.md#image) emits typed SSA into basic blocks as it visits the checked AST. Loop labels and terminators close blocks, and forward branches refer to source sites until resolved. At routine completion, the frontend drops unreachable blocks and assigns frame slots.
One word per register holds its type ID, role, pin flag, and address flag; a later address use pins earlier accesses of the same binding. SSA construction renames definitions, inserts block parameters at joins, initializes undefined live-ins to zero, and assigns definition IDs in source order. Operands are read before installing the destination ID; once the ID count is known, types, roles, and tracing flags are copied to dense arrays.
Each block stores IDs only for live or defined registers, indexed by word offset plus the count of lower set bits. When an outgoing ID changes, only successor blocks are revisited. The verifier builds a dominator tree storing each subtree as a preorder interval for constant-time dominance checks; CSE visits blocks in the same order. Single-block and trivial two-block graphs build the tree without temporary traversal buffers.

SSA construction, register allocation, and stack maps share one solver that visits blocks in descending order. The first pass schedules blocks with self-edges or back-edges; when entry liveness changes, predecessors are queued at most once even if both branch edges share a target.
Frame construction owns live intervals and live-out bit sets until stack maps finish. The solver extends intervals only over set bits and counts calls across each operation and terminator (including scheduler polls); equal counts at interval ends mean no call crosses the interval.

In release builds, the driver runs a two-phase SSA pipeline across reachable program routines. Phase one lowers `Std.Math.Sqrt` to `Op.FloatSqrt` and `Std.Math.Abs` to `Op.FloatAbs`, turns self-recursive tail calls into loop back-edges, runs constant propagation, CFG simplification, CSE (including pure `Op.GetField` reads), and DCE, and marks small loop-free leaf routines for inlining.

Constant propagation evaluates direct [pure scalar calls](../../language/functions/pure.md#compiler-optimization) with known integer or Boolean arguments (no captures, pinned slots, or debugger state; limits of 128 SSA values and 512 executed steps). It transfers block arguments simultaneously, follows the selected branch, uses scalar folding rules, and checks `uint64` divisors; any failure, nested call, or exhausted budget keeps the original call. CSE can reuse a dominating call with matching target and operands.

Module optimization devirtualizes zero-capture closure calls, splices small capturing closures at call sites, runs up to three bottom-up inlining rounds with SROA and CSE, and specializes higher-order routines with known zero-capture closures. Phase two inlines hot leaf calls (including trivial wrappers and single-use leaf calls in repeating loops, with a separate cap for non-tiny callees) and [direct calls in loops](native-inlining.md), elides direct local `var` borrows into slot accesses, promotes non-escaping slots with `mem2reg`, applies SROA to non-escaping records and variants, lowers fixed-length array-append loops into pre-allocated `AllocArray` and inline `InitElement` stores, runs scalar cleanup, reduces power-of-two division and remainder, and removes proven bounds checks.
For the built-in runtime, two reads of the same `var` handle share the first checked value within a block until a call, write, or borrow change ends reuse. Development builds and the C11 snapshot apply the same rule; debug builds verify SSA construction and skip optimization passes.

Copy propagation, graph compaction, and DCE each own a zeroed scratch region of flags and integer indices (DCE reuses marking buffers for value maps and instruction positions) and release the region on return even when unchanged.

The [membership pass](../../../../src/fpas/compiler/compiler/ssa/passes/membership.fpas) runs after constant propagation and can replace `in` over three or more constants of the same machine integer, character, Boolean, or fieldless enum type (range span at most 63) with a 64-bit mask after an unsigned range check. Scalar replacement drops the array only if unused elsewhere; other lists keep comparison chains or runtime search. See the [native test](../../../../tests/native/numerics/ssa_membership.fpas) and [membership benchmark](../cli/benchmarks.md#workloads).

Scalar replacement follows field reads through local record updates (returning the replacement for the changed field and the original record otherwise). When removing a wrapper exposes another constructor, copy propagation and DCE re-run first, covering records inside options and payload enums while keeping side-effecting field initializers in source order.

At branch merges, [scalar replacement](../../../../src/fpas/compiler/compiler/ssa/passes/sroajoins.fpas) checks incoming arguments of block parameters: if all come from known constructors or record updates, only read fields and tags are passed, sharing parameters for identical field types and reference flags. Zero placeholders for missing or differently typed fields are allowed only when a dominating tag test excludes every conflicting payload read. The [branch pass](../../../../src/fpas/compiler/compiler/ssa/passes/tagbranches.fpas) forwards known tags directly before checking nested records. See the [SSA tests](../../../../tests/fpas/compiler/unit/ssasroajoins.fpas) and [native fixture](../../../../tests/native/numerics/ssa_joins.fpas).

Updates stay intact when the receiver cannot be traced to a local constructor, or when values escape through returns, calls, or unresolved edges. Owned objects keep separate instructions and release operations.

The [integer passes](native-integers.md#integer-range-checks) simplify division, reuse quotients, and remove overflow checks proven safe by comparisons.

After specialization and inlining, [borrow origin analysis](../../../../src/fpas/compiler/compiler/ssa/passes/borroworigins.fpas) follows copies, field/index paths, and block arguments. Checked `var` parameters start active; calls skip argument checks when a handle is active on every path without conflicting child borrows, and direct calls reuse the existing handle when its temporary has exactly two uses (the call and its immediate end) across instructions, terminators, and edge arguments. Empty-path reads and writes use the root slot directly; if [path analysis](#frame-allocation) proves all callers pass a root, the length check is removed. Field/element accesses keep runtime calls for packed arrays and shared parents; resource, ambiguous, and loop-carried handles keep checks. The first 64 input positions use a bit mask, with indirect call targets at position zero.

The [global borrow analysis](../../../../src/fpas/compiler/compiler/ssa/passes/borrowglobals.fpas)
numbers only globals that have a place. At each call it records the roots of active local borrows.
It propagates incoming roots through direct calls and connects indirect calls to all closure targets.
Callbacks, resource release routines, and task graph nodes can start with any root borrowed.
The compiler sets `Aux1` to one on a global read or write only when both local and
incoming borrows permit the access. [Global initialization and task checks](native-globals.md#root-frame) still apply.

The linear-scan allocator assigns no location to a word constant. The encoder writes the constant at each use.
The allocator maps other scalar values to caller-saved and callee-saved general-purpose registers.
It visits interval starts in program order. At each position it releases registers and slots from the previous position before assigning new values in value ID order.
Each value needs one link for its start, its release and its spill slot. The scan takes linear time in the number of values and program positions.
A bit mask for each register pool selects the first available register in target order. This favors volatile registers and short vector encodings.
Each instruction has two positions in a live interval. A byte vector operation with two inputs can write its result at the second position, after both reads.
The result can reuse the register of an input that has no further uses.
For a spilled [byte mask](../../../../src/fpas/compiler/compiler/ssa/allocation/maskmoves.fpas), the allocator checks which registers the comparison and both exits still need.
It can use the target parameter register or a free caller-saved register if the mask dies on that edge and no poll intervenes.
The allocator can assign a scalar result to a reserved argument register only if the next instruction consumes it for the last time.
The allocator gives [direct strong references](native-ownership.md#direct-reference-operations) their own frame slots so the unwinder can find each initialized hold.
Separate spill pools prevent a scalar or an implicit reference from occupying a direct slot.
The [SSE2 encoder](../../../../src/fpas/compiler/compiler/backend/x64/machine/floats.fpas) reserves XMM0 as its accumulator and uses XMM1 through XMM5 for block-local floating-point values.
Arithmetic and direct numeric conversions can exchange `float64` results in those registers.
Register copies use `MOVAPS` to replace both lanes. A scalar register copy would read the old upper lane.
During float-to-integer conversion, RDX preserves the low 64 bits of XMM1 across range and fraction checks.
Excess results and scalar float values that cross calls or block boundaries use frame slots.
Debug builds use slots for all values.
[FPASM variants](fpasm.md#cpu-variants) share the CPU probe with automatic loops.
The [vector allocator](fpasm.md#native-code) assigns XMM and YMM values to one register bank and separate spill slots.
See [native SIMD and loop vectorization](native-vector-loops.md) for inline `float32`/`float64` instructions, paired `float64` arithmetic, automatic SSE2/AVX2 loop vectorization, and `FPAS_SIMD` selection.

The encoder reads fields, tags, enum ordinals, array lengths and elements directly. It loads the bits of `float16` and `float32` into a register.
A null or bounds failure goes to a separate path that clears the safepoint map ID. Liveness treats the successful path as call-free.
For integer arrays the compiler can prove the bounds of an `int64` index from a prior read or a length test on the same array.
A counted loop can start at zero and end at `Items.Length() - 1`. The entry must test the upper bound.
Only the path where the index differs from that same bound can increment the index by one and repeat the loop.
A successful read or length test also proves that the array exists. A proven read needs only the indexed load.

Native records, variants and closures store [field masks](native-layout.md#object-kinds) inline for up to 64 fields or captures.
Larger constructions use the heap path and can refer to immutable bitmaps in the executable.

- [SSA opcodes and effects](../../../../src/fpas/compiler/compiler/ssa/opcodes.fpas), [SSA model](../../../../src/fpas/compiler/compiler/ssa/model.fpas), [raw-memory scratch buffers](../../../../src/fpas/compiler/compiler/ssa/scratch.fpas), [construction](../../../../src/fpas/compiler/compiler/ssa/build.fpas), and [verification](../../../../src/fpas/compiler/compiler/ssa/verify.fpas)
- [CFG simplification](../../../../src/fpas/compiler/compiler/ssa/passes/simplify.fpas), [live intervals](../../../../src/fpas/compiler/compiler/ssa/allocation/liveness.fpas), [linear-scan register allocation](../../../../src/fpas/compiler/compiler/ssa/allocation/regalloc.fpas), and [regalloc and simplify tests](../../../../tests/fpas/compiler/unit/ssaregalloc.fpas)
- [Self tail-call lowering](../../../../src/fpas/compiler/compiler/ssa/passes/tailcalls.fpas), [leaf inlining](../../../../src/fpas/compiler/compiler/ssa/passes/inline.fpas), [call splicing and borrow elision](../../../../src/fpas/compiler/compiler/ssa/passes/inlinesplice.fpas), [slot promotion](../../../../src/fpas/compiler/compiler/ssa/passes/mem2reg.fpas), [scalar replacement](../../../../src/fpas/compiler/compiler/ssa/passes/sroa.fpas), and [high-level SSA tests](../../../../tests/fpas/compiler/unit/ssahighlevel.fpas)
- [Array initialization lowering](../../../../src/fpas/compiler/compiler/ssa/passes/arrayinit.fpas), [closure devirtualization and splicing](../../../../src/fpas/compiler/compiler/ssa/passes/closures.fpas), [higher-order specialization](../../../../src/fpas/compiler/compiler/ssa/passes/specialize.fpas), [SSA pipeline driver](../../../../src/fpas/compiler/compiler/ssa/pipeline.fpas), [array initialization tests](../../../../tests/fpas/compiler/unit/ssaarrayinit.fpas), [closure tests](../../../../tests/fpas/compiler/unit/ssaclosures.fpas), and [native closure fixture](../../../../tests/native/numerics/ssa_closures.fpas)
- [Constant propagation](../../../../src/fpas/compiler/compiler/ssa/passes/constantpropagation.fpas), [constant evaluation](../../../../src/fpas/compiler/compiler/ssa/passes/constantevaluation.fpas), [constant calls](../../../../src/fpas/compiler/compiler/ssa/passes/constantcalls.fpas), [strength reduction](../../../../src/fpas/compiler/compiler/ssa/passes/strengthreduction.fpas), [graph tests](../../../../tests/fpas/compiler/unit/ssaconstants.fpas), and [native fixture](../../../../tests/native/numerics/ssa_constants.fpas)
- [Common subexpression elimination](../../../../src/fpas/compiler/compiler/ssa/passes/commonsubexpressions.fpas), [dominance and value-numbering tests](../../../../tests/fpas/compiler/unit/ssacse.fpas), and [native overflow fixture](../../../../tests/native/numerics/ssa_cse.fpas)
- [Dead code elimination](../../../../src/fpas/compiler/compiler/ssa/passes/deadcodeelimination.fpas), [liveness and edge tests](../../../../tests/fpas/compiler/unit/ssadce.fpas), and [discarded sum fixture](../../../../tests/native/numerics/ssa_dce.fpas)
- [Bounds check elimination](../../../../src/fpas/compiler/compiler/ssa/passes/boundscheckelimination.fpas), [control-flow traversal](../../../../src/fpas/compiler/compiler/ssa/controlflow.fpas), and [proof tests](../../../../tests/fpas/compiler/unit/ssabounds.fpas)
- [Borrow check elimination](../../../../src/fpas/compiler/compiler/ssa/passes/borrowcheckelimination.fpas) and [borrow-check tests](../../../../tests/fpas/compiler/unit/ssaborrows.fpas)
- [Native array reads](../../../../tests/native/numerics/ssa_bounds.fpas), [ascending array loops](../../../../tests/native/numerics/ssa_loop_bounds.fpas), and [application read override](../../../../tests/native/numerics/ssa_bounds_override.fpas)
- [Register allocation and frame layout](../../../../src/fpas/compiler/compiler/backend/x64/frames/layout.fpas)
- [Floating-point pair tests](../../../../tests/native/numerics/float64_pairs.fpas)
- [Graph tests](../../../../tests/fpas/compiler/unit/scalarssa.fpas), [native fixture](../../../../tests/native/numerics/ssa_accumulate.fpas), [local borrow caller](../../../../tests/native/numerics/ssa_local_borrow.fpas), [borrow controls](../../../../tests/native/numerics/ssa_borrow_controls.fpas), and [execution tests](../../../../tests/native/numerics/scalarssa.fpas)

### Global constants

Before it lowers a release program, the backend evaluates the initializers of immutable scalar globals in declaration order.
If an initializer reduces to one constant, the backend replaces each read of that global with the constant.
The global keeps a slot only if other code still refers to it. Mutable globals and initializers with effects stay unchanged.

- [Global constant substitution](../../../../src/fpas/compiler/compiler/ssa/passes/globalconstants.fpas)

### Fieldless enums

A fieldless enum value is an interned object with an ordinal. The backend compares two such values by their ordinals.
The ordinal of a constant member becomes an immediate operand.

- [Enum comparison lowering](../../../../src/fpas/compiler/compiler/ssa/passes/enumerations.fpas)

### Exclusive values

Arrays, records, and dictionaries have value semantics. An update returns a new value and leaves other copies unchanged.
The backend marks an update as consuming when its source has no later use. The runtime can then change an
[exclusive object](native-heap.md#exclusive-values) in place.

The pass follows arrays, records, and dictionaries through one routine.
Before another reference to a possibly exclusive object can exist, the pass inserts a `Share` operation.
`Share` clears the update permission. It preserves the information about counted references.
A consuming update can regain it when ARC finds one strong hold and no weak observation.
The following uses can create another reference.

- A store into a container, a closure, a slot, or a global.
- A call argument or a return value.
- A second use of the value after the update.

The load analysis covers values in slots, globals, and borrows. A load stays exclusive in two cases:

- The routine only reads the value while the storage is unchanged.
- An update consumes the value and its result returns to the same storage.

The read check follows the live value through branches and loops.
It stops at a write, an argument to a block or a call, or the search limit.

For a scalar append, the x64 backend checks the available capacity in elements.
It writes the element and increases the length only if the array is exclusive and has space.
The runtime handles shared arrays, full arrays and reference elements.

A dictionary removal reads the key. It can consume the dictionary when it writes the result back to the same storage.
If the source stays live, the pass inserts `Share` before removal. A missing key can return the source itself.

- [Consuming updates and sharing](../../../../src/fpas/compiler/compiler/ssa/passes/exclusive.fpas)
- [Read paths](../../../../src/fpas/compiler/compiler/ssa/passes/readpaths.fpas)
- [Load analysis](../../../../src/fpas/compiler/compiler/ssa/passes/exclusiveloads.fpas)
- [Encodings for updates](../../../../src/fpas/compiler/compiler/backend/x64/machine/updates.fpas)
- [Value semantics fixture](../../../../tests/native/runtime/exclusive_values.fpas)

### Runtime inlining

When the compiler builds the [runtime archive](../build/runtime-archive.md), it inlines small raw leaf routines into their callers.
Up to four rounds also inline routines that become leaves.
Calls to a routine with an entry binding stay calls, because an application can override that routine.
Routines that reserve static storage also stay calls.

- [Runtime inliner](../../../../src/fpas/compiler/compiler/ssa/passes/runtimeinline.fpas)

### Stack maps

In release builds, routines with liveness information publish their references through stack maps. Raw runtime routines have no shadow frame.
In debug builds and frames without stack maps, ARC counts all initialized reference slots.

The stack-map pass lowers the verified [ownership plan](native-ownership.md#transfer-plans).
It starts with the obligations of the outgoing edges and works backwards.
At each step it restores moved and ended inputs and removes the destination.
A retained input already has a hold in the continuation.
For each instruction or terminator that can call the runtime, the pass maps all values live before it.
Call inputs stay roots during the call. Equal maps share one ID. ID 0 identifies the empty map.

The allocator keeps managed values out of registers across calls.
Maps exclude direct counts. They list the remaining live spills and local slots that only loads, stores, clears and sharing operations access.
A load or a share needs the old value. A store or clear ends its lifetime.
At each branch, the compiler takes the union of the slots needed by the successors.
Before the first hook, entry counts direct parameters and captures. Inline entry maps the remaining value parameters and captures.
Runtime entry keeps the remaining incoming values in the permanent bitmap.
Addressed slots, owners and task graph storage also stay in the bitmap.

For [frame objects](native-layout.md#frame-objects), a map can list reference fields while the object is live.
Copies, edge arguments, local stores and nesting can keep an object reachable through another value.
The bitmap keeps those fields visible throughout the call. Known frame addresses need no strong count.

Before each call, the emitter updates the map ID in the upper half of the frame count word if it changed.
The maps follow the reference bitmap in the routine layout table. At a commit, ARC counts the slots in the selected map.

With default runtime entries, the emitter can link mapped frames inline outside the [worker call graph](native-ownership.md#worker-reachability).
Entry clears only unfilled pinned slots. Active tasks and runtime hooks require the entry hook.
Otherwise, call-free, trap-free, slot-free leaves can skip shadow-frame linking and unlinking.
A routine with one integer parameter can also [return before the prologue](../../../../src/fpas/compiler/compiler/backend/x64/machine/frames/earlyreturn.fpas).
The entry must compare the parameter with an immediate and return the parameter or an integer constant without other work.
Integer leaves and routines that call only themselves can link frames with zero roots if they have no slots, captures, references, owners or borrows.
Direct integer recursion can also use [partial inlining](native-layout.md#partial-inlining).
The frame preserves stack traces and hooks. Entry can copy [register arguments](native-layout.md#register-arguments) directly into callee-saved registers.
The [native tests](../../../../tests/native/numerics/earlyreturn.fpas) check [recursive returns](../../../../tests/native/numerics/ssa_early_return.fpas), writes, integer and stack overflow traces, and profiler counts.

- [Stack-map computation](../../../../src/fpas/compiler/compiler/ssa/ownership/stackmaps.fpas)
- [Stack-map tests](../../../../tests/fpas/compiler/unit/ssastackmaps.fpas) and [root lifetime fixture](../../../../tests/native/runtime/root_lifetime.fpas)
- [Inline frame entry and map tables](../../../../src/fpas/compiler/compiler/backend/x64/machine/frames/entry.fpas)

### PC tables

In release builds, each program routine with source locations records a sorted code-offset
PC table after its machine code instead of emitting runtime `Frames.Trace`
stores. Each entry stores a byte offset from the routine's code start, a
source line, and a relative path offset. Entry 0 holds the routine's entry
location at code offset 0.

Trapping arithmetic, floating-point, and global checks jump to deduplicated
five-byte cold call stubs at the end of the routine. Each cold stub calls the
shared error stub with a standard frame pointer so the runtime can recover the
exact trapping source line.

To map a release frame to a source line, the runtime walks the native frame
pointer chain from `Runtime.Memory.FramePointer()` to the target frame,
reads the saved return address, and binary-searches the PC table. Debug
builds store IR instruction indices in
`FrameInstruction`.

- [Code-offset PC tables and cold trap stubs](../../../../src/fpas/compiler/compiler/backend/x64/pctable.fpas)

## Machine code stage

The [word emitter](../../../../src/fpas/compiler/compiler/backend/x64/machine/bits.fpas) implements wrapping arithmetic, counts, rotations and permutations on baseline x86-64.
The [C memory emitter](../../../../src/fpas/compiler/compiler/backend/x64/machine/cmemory.fpas)
emits typed memory access, address arithmetic, text conversions, raw float bit conversions, and C block operations.
The [raw foreign call emitter](../../../../src/fpas/compiler/compiler/backend/x64/machine/foreignraw.fpas)
emits direct calls for `@Runtime.Routine` C imports.

The x86-64 selector turns a verified SSA routine into a machine routine with virtual registers and block indices.
It selects word and float instructions, SDK calls and inline object access. It preserves source sites and cancellation polls.
Each edge has parallel moves for the target parameters. The encoder orders the moves and uses RCX to break cycles.
For an unconditional FPASM loop update with one move, it can add or subtract directly in the counter register.

The encoder uses the SSA allocation to select registers, frame slots and immediate operands.
The [atomic emitter](atomics.md#ssa-and-x86-64) handles integer cells and checked raw addresses.
The [indexed encoder](../../../../src/fpas/compiler/compiler/backend/x64/machine/indexed.fpas) combines the base, scaled index and displacement for arrays and FPASM spans.
A word comparison used only by the final branch can share its flags with that branch.
The encoder resolves branches and PC offsets as it writes instructions. The SDK runtime uses the same code.
The [loop layout pass](../../../../src/fpas/compiler/compiler/backend/x64/machine/looplayout.fpas) can place a vector loop test after its body.
The entry still goes to the test. The next group starts at the target of one backward conditional branch.
The layout keeps the original block IDs for jumps, ownership, stack maps and source sites.
In release builds the pass can skip up to 31 bytes before a short span loop and up to 63 before a proven array loop or a rotated vector loop.
For a scalar loop that ends its header with a comparison, the pass can align the header to 32 bytes.
It looks for a direct jump back to the header within four blocks and puts the padding outside the loop.
The [loop placement test](fpasm-ranges.md#scalar-loop-placement) measures the effect of the start address.

In serial release builds a routine can jump to a callee if it returns the result unchanged.
This includes procedures, indirect closure calls and callees with more arguments.
The caller disappears from the stack trace. Direct calls into `Std.Test.Assert` retain the assertion site.
Frames with slots, cleanup, borrows or owned parameters use ordinary calls. Active tasks and runtime hooks also require ordinary calls.
A frame with local objects needs an ordinary call if an argument or the closure target is a managed reference.

For array arguments the largest tail call determines the window after the [task state](native-layout.md#heap-and-task-state).
The emitter resolves the target before it writes arguments. It unlinks the shadow frame, restores registers and jumps.
The callee copies the arguments into its own slots before the next safepoint. The window adds no holds.

- [Mutual tail calls and postcondition fixture](../../../../tests/native/numerics/ssa_tail_calls.fpas)
- [Machine routine and virtual registers](../../../../src/fpas/compiler/compiler/backend/machine/model.fpas)
- [x86-64 instruction selection](../../../../src/fpas/compiler/compiler/backend/x64/machine/select.fpas)
- Array selection uses the [element layout](native-layout.md#object-kinds) for literals, factories and indexed access.
- [x86-64 machine emission](../../../../src/fpas/compiler/compiler/backend/x64/machine/emit.fpas)
- [Arithmetic encodings](../../../../src/fpas/compiler/compiler/backend/x64/machine/arithmetic.fpas) and [operand forms](../../../../src/fpas/compiler/compiler/backend/x64/machine/operands.fpas)
- [Edge moves and branches](../../../../src/fpas/compiler/compiler/backend/x64/machine/transfers.fpas)
- [Operand and edge move fixture](../../../../tests/native/numerics/ssa_operands.fpas)
- [Managed calls and objects](../../../../src/fpas/compiler/compiler/backend/x64/machine/managed.fpas)
- [Foreign calls](../../../../src/fpas/compiler/compiler/backend/x64/machine/foreign.fpas)
- [Array construction and inline object operations](../../../../src/fpas/compiler/compiler/backend/x64/machine/objects.fpas)
- [Runtime and memory operations](../../../../src/fpas/compiler/compiler/backend/x64/machine/runtimeops.fpas)

### Frame allocation

After late SSA optimization, the x64 backend reserves frame slots for remaining records,
payload variants, closures and array literals of 1 to 16 elements whose uses stay in the current frame and known callees
without overlapping an earlier live alias across a loop.
It constructs the ordinary object header and fields directly in those slots.
See [escape analysis](compiler-ir.md#escape-analysis) and [frame objects](native-layout.md#frame-objects).
The [frame layout pass](../../../../src/fpas/compiler/compiler/backend/x64/frames/objects.fpas) reserves slots and marks the bitmap.
For eligible direct calls, the callee can construct a record, `option`, or `result` in [caller storage](native-layout.md#caller-storage).

Writable paths also stay in pinned slots. Each root stores a slot address and each
extension stores its parent and selector. For local and global roots, the compiler
reserves the exact [borrow payload](native-layout.md#borrows) in the frame.

For a forwarded `var` argument, the [path analysis](../../../../src/fpas/compiler/compiler/ssa/passes/borrowpaths.fpas)
computes the maximum incoming selector count across direct calls.
The frame reserves space for this prefix and the selectors that the routine adds.
Recursion that forwards an unchanged path preserves the bound.
An unknown prefix or a prefix longer than eight selectors requires a heap borrow.
This includes indirect entry points and recursive paths that grow on each call.
Both storage locations use the same conflict checks and unwinding.
The [path tests](../../../../tests/fpas/compiler/unit/ssaborrowpaths.fpas) check these limits.

The [frame-object fixture](../../../../tests/native/numerics/ssa_frame_objects.fpas) exercises
nested frame objects, direct calls, control-flow merges, comparisons, dictionary lookups, loop-local and
loop-carried objects, recursive `var` forwarding, indirect closure invocation, escaped values, and ARC commits during a call.

## Runtime routines

The runtime project supplies default entry bindings and ABI routines.
The linker selects application overrides before resolving calls or callback addresses.
Read-only flags identify custom bindings. Raw static storage for retained routines goes in writable data.

## Linking

The writer [patches references](../../../../src/fpas/compiler/compiler/backend/code/fixups.fpas) to emitted routines, data and platform loader slots.
Only emitted code can add a platform binding.

## PE linking

On Windows the image base is `0x140000000` and code starts at RVA 4096.
The writer separates code from writable data. Each loader import belongs to the descriptor for its library.

- [Import directory](../../../../src/fpas/compiler/compiler/backend/formats/pe/imports.fpas)
- [PE32+ image assembly](../../../../src/fpas/compiler/compiler/backend/formats/pe/writer.fpas)

## ELF linking

On Linux and FreeBSD, the image base is `0x400000` and code starts at file offset 4096.
The loader resolves symbols into GOT entries in the writable segment.
The run path includes `$ORIGIN`.

- Linux (`Elf.Glibc`) sets `EI_OSABI` to `0`, `PT_INTERP` to `/lib64/ld-linux-x86-64.so.2`, and GNU symbol versions (`GLIBC_2.3`).
- FreeBSD (`Elf.FreeBsd`) sets `EI_OSABI` to `9`, `PT_INTERP` to `/libexec/ld-elf.so.1`, and a `NT_FREEBSD_ABI_TAG` `PT_NOTE`.
  It emits `libc.so.7` `FBSD_1.2` through `FBSD_1.8` symbol version needs (`FBSD_1.5` for 64-bit `stat`, `dirent`, and `kevent`) with zero `GLIBC_*` entries.
  It exports `environ` and `__progname`, and links `libc.so.7`, `libm.so.5`, `libthr.so.3`, `libssl.so.35`, and `libcrypto.so.35`.

- [Shared ELF loader policy and symbol tables](../../../../src/fpas/compiler/compiler/backend/formats/elf/policy.fpas)
- [glibc interpreter, supported libraries, and loader tables](../../../../src/fpas/compiler/compiler/backend/formats/elf/glibc.fpas)
- [FreeBSD interpreter, ABI note, supported libraries, and loader tables](../../../../src/fpas/compiler/compiler/backend/formats/elf/freebsd.fpas)
- [ELF image assembly](../../../../src/fpas/compiler/compiler/backend/formats/elf/writer.fpas)

## Executable headers

PE32+ executables default to the Windows console subsystem (`3`).
Set `"subsystem": "gui"` in a program manifest to emit the Windows GUI subsystem (`2`) without a console window.

- [PE32+ headers](../../../../src/fpas/compiler/compiler/backend/formats/pe/headers.fpas)
- [PE subsystem tests](../../../../tests/native/toolchain/pesubsystem.fpas)
- [ELF headers and program headers](../../../../src/fpas/compiler/compiler/backend/formats/elf/headers.fpas)

## Executable output

The backend writes a temporary file beside the requested path. It moves the file on Windows and creates a hard link on Linux.
Both operations require a new path. The image ends with the `FPASOUT1` tag, an owner ID and a checksum.
The [incremental build](../../../../src/fpas/compiler/compiler/output/incremental.fpas) stages this image separately.
It can replace a [verified output](../cli/cli.md#compiler-invocation) after it checks the inputs and destination again.

- [Executable driver](../../../../src/fpas/compiler/compiler/backend/executable.fpas)
- [Staged file output](../../../../src/fpas/compiler/compiler/backend/output.fpas)
