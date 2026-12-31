# Native ownership verification

The [x64 generator](../../../../src/fpas/compiler/compiler/backend/x64/generate.fpas) checks each final SSA graph before frame layout.
This includes debug builds, specialized routines and individual routine builds.
The [frame layout](../../../../src/fpas/compiler/compiler/backend/x64/frames/layout.fpas) assigns a location to each strong reference.
The x64 emitter uses the verified plan for direct counts.
The [stack-map pass](../../../../src/fpas/compiler/compiler/ssa/ownership/stackmaps.fpas) describes the remaining references for the [native heap](native-heap.md).

## Transfer plans

The [rules](../../../../src/fpas/compiler/compiler/ssa/ownership/rules.fpas) use the checked type and the SSA role.
The [plan](../../../../src/fpas/compiler/compiler/ssa/ownership/model.fpas) records the lifetime of each SSA name and frame slot separately.

| Value | Rule |
| --- | --- |
| Ordinary managed value | Move one reference to each consuming use. Retain an extra reference when the source must survive. |
| Closure | Transfer each ordinary managed capture. Keep the closure live during a call. Acquire a local hold for each strong capture at entry. |
| Place or `var` handle | Keep its authority and backing storage valid. End a local borrow with `EndBorrow`. |
| Scoped resource | Keep the existing owner list and cleanup procedure. Ending an SSA name does not release the resource. |
| Borrowed resource | Lend it to an immediate [nonescaping callback](../../language/functions/closures.md#callback-lifetimes). The enclosing scope retains the release obligation. |
| Frame slot | Own each initialized strong reference separately. Acquire on load. Publish a replacement before releasing the old contents. |
| Weak cell | Treat the cell as a strong value. Exclude its weak target. Acquire a successful promotion. |
| Scalar or raw address | Apply no implicit reference operation. |

The [type table](../../../../src/fpas/compiler/compiler/image/typetable.fpas) preserves the resource property in the [SSA descriptor](../../../../src/fpas/compiler/compiler/ssa/program.fpas).
This distinguishes a borrowed resource from a `var` handle after copy elimination.
An anonymous callback can borrow the resource. It cannot capture the handle.

The [planner](../../../../src/fpas/compiler/compiler/ssa/ownership/planner.fpas) solves [liveness](../../../../src/fpas/compiler/compiler/ssa/allocation/liveness.fpas) across loops.
It then walks each block backwards.

1. Prepare all retains before the first move. Count repeated operands separately.
2. Keep reads valid until the operation commits. Move the final consuming occurrence.
3. Establish the result before ending the last reads. End an unused strong result at its definition.
4. Execute the transfers for the selected edge. Bind all target parameters in parallel.

A site refers to the slots, fields or argument window of its SSA instruction.
Its cleanup rule applies to the live names and initialized slots at that point.
The caller stages the arguments before it gives up a moved reference.
The callee owns its initialized parameter locations.
A partial constructor must release its initialized fields on failure.
A return or raise must preserve its payload during cleanup.

## Direct reference operations

The [x64 ARC emitter](../../../../src/fpas/compiler/compiler/backend/x64/machine/arc.fpas) calls short [count routines](../../../../src/fpas/compiler/compiler/backend/x64/machine/counts.fpas) shared by the executable.
It emits the atomic routines only for programs that can use workers.
When a non-adopting instruction receives a direct value (including an atomic cell stored in a record with a `release` procedure), the emitter clears the direct proof before the source drop so the deferred edge acquisition cannot observe a freed object.
The [atomic release test](../../../../tests/native/arc/atomic_release.fpas) covers moved and live atomic cells stored in `using const` release records.
Global initialization precedes these routines and increments its counts inline.
A null value or a frame object needs no heap count. A possible heap return still needs a check.
The final drop jumps to a shared stub that preserves the live registers.

An [FPASM span](fpasm.md#checked-spans) holds the array root until the last use of its data.
Reading its address or length and keeping the root alive at a loop edge do not publish a reference.
These operations preserve the reference count proof.

The [instruction emitter](../../../../src/fpas/compiler/compiler/backend/x64/machine/emit.fpas) applies each transfer at its instruction.
A moved copy changes the location of one hold. Reading a field acquires a hold before its parent can die.
On a branch, the [edge emitter](../../../../src/fpas/compiler/compiler/backend/x64/machine/transfers.fpas) retains duplicate arguments before the parallel assignment.
It clears a moved slot only if the assignment left it empty.

The [call emitter](../../../../src/fpas/compiler/compiler/backend/x64/machine/managed.fpas) checks borrows before it transfers arguments.
The [entry code](../../../../src/fpas/compiler/compiler/backend/x64/machine/frames/entry.fpas) counts parameters and captures before the first hook.
An outstanding hold protects a result across the return to its caller.
On failure, the [unwinder](../../../../src/fpas/runtime/native/runtime/frames.fpas) retires the initialized direct slots after scope cleanup.

## Worker reachability

The [worker analysis](../../../../src/fpas/compiler/compiler/ssa/passes/workers.fpas) includes all closure targets, graph nodes, callbacks, initializers and release routines.
It follows direct calls through specialized routines. Each reachable routine keeps atomic counts and loop polls.
Other routines run on the calling thread outside worker scopes.
They can link their frames directly to the process execution cells.
Only serial programs use the shared argument window for tail jumps.
Debug programs, application overrides and isolated routine builds keep the program-wide setting.

## Borrowed reads

The [read pass](../../../../src/fpas/compiler/compiler/backend/x64/frames/readholds.fpas) checks each field or element load before register allocation.
It can omit a retain and its matching drops when the parent covers all uses of the child.
The pass checks the last read on each arm of a short branch.
It keeps an independent hold across a call, mutation, loop or transfer to a block parameter.

When a consuming update writes back to the same storage, that storage protects the value.
The [exclusive load analysis](../../../../src/fpas/compiler/compiler/ssa/passes/exclusiveloads.fpas) checks each root and component.
The [exclusive pass](../../../../src/fpas/compiler/compiler/ssa/passes/exclusive.fpas) marks the load in `Aux2`.
The read pass can then omit the extra hold that would force a copy at each update.
The [global update test](../../../../tests/native/profile/global_updates.fpas) checks that array and
dictionary growth preserve earlier snapshots and use a bounded number of allocations.

A write below a shared record, array or dictionary copies the shared part of the path.
The [store](../../../../src/fpas/runtime/native/runtime/places/access.fpas) marks each new parent as exclusive.
If the root changes, the outermost borrow of a field or element protects that copy.
The [runtime](../../../../src/fpas/runtime/native/runtime/borrows.fpas) clears its exclusive flag when the borrow ends or unwinds.
The [nested update test](../../../../tests/native/profile/nested_updates.fpas) checks two disjoint borrows and three snapshots.
The [suspended borrow test](../../../../tests/native/runtime/suspended_borrow_arc.fpas) covers normal return and panic.

## Field transfers

A serial constructor can take all strong fields directly from their final input locations.
The [emitter](../../../../src/fpas/compiler/compiler/backend/x64/machine/managed.fpas) sets bit 33 of the shape for this transfer.
The [runtime entry](../../../../src/fpas/runtime/native/runtime/abi/values.fpas) gives the result its construction hold.
Each moved reference already contributes one count. The emitter clears its source slot only after successful construction.
Aliased inputs, frame objects and caller buffers keep the ordinary field accounting.

The [array pass](../../../../src/fpas/compiler/compiler/ssa/passes/arrayinit.fpas) can preallocate a serial array of references.
The runtime gives the array a counted hold before the first element store. Unwritten slots contain zero.
Each [element store](../../../../src/fpas/compiler/compiler/backend/x64/machine/objects.fpas) takes a moved hold or acquires a copy.
The [initialization test](../../../../tests/native/arc/initialization.fpas) checks aliases, an empty array and failure after a partial fill.

## Constructor reuse

The [pairing pass](../../../../src/fpas/compiler/compiler/backend/x64/frames/reuse.fpas) looks for a final read before a compatible constructor in the same block.
Only operations that cannot expose the old value can separate the two instructions.
The pass excludes debug builds and objects with known frame storage.
One direct slot keeps the old value alive until the constructor consumes it.

The [runtime check](../../../../src/fpas/runtime/native/runtime/heap/reuse.fpas) requires one live owner, the same object kind and the exact payload size.
A weak observation or a scoped owner prevents reuse.
A fully counted scalar array has no outgoing references to update.
A fully counted record, variant or closure can keep its field holds when the mask and all referenced addresses match.
Otherwise, the runtime saves the old field references before it replaces the tag, reference mask and payload.
If the check fails, the ordinary constructor allocates the result.
The ordinary constructor installs the result before the emitter releases the saved reference.
Objects with deferred drops from live container mutations (`ObjectState = 1`) skip speculative settles so loops over large record arrays stay linear in time.

The [constructor test](../../../../tests/native/arc/reuse.fpas) checks live aliases, duplicate fields, packed elements, variant tags and weak observations.
The [settle-storm test](../../../../tests/native/arc/settle_storm.fpas) checks that updating a large array of records in a loop avoids repeated settles.
The [lifetime benchmarks](../cli/benchmark-lifetimes.md#constructor-reuse) report how often the check succeeds.

## Recursive constructors

The [recursive builder analysis](../../../../src/fpas/compiler/compiler/backend/x64/frames/recursive.fpas) checks each caller and each return.
A serial builder can transfer parameter and result holds when each return constructs a variant.
Its calls must be direct self calls. Indirect entries, tail jumps, worker code, and scoped owners keep the ordinary call protocol.

After staging the children, the caller can release a private node's old fields before the first recursive call.
This lets each child become the sole owner of its storage.
The direct token slot keeps the empty node alive across calls and covers failure during descent.
On return, the runtime checks the node's size, weak observers, and count again before filling its fields.
When the constructor takes all field holds, the token hold becomes the result hold.
If the node cannot be reused, the runtime releases the token after a successful allocation.
Shared nodes retain their old contents.

The [recursive test](../../../../tests/native/arc/recursive.fpas) covers live aliases, shared subtrees, weak observers, changes in node size and failure in the last leaf.
The [native ARC tests](../../../../tests/native/runtime/serialarc.fpas) check the reuse counts and the final heap.

## Runtime entries

The [catalog](../../../../src/fpas/compiler/compiler/source/runtimecontracts.fpas) lists the result first and then one contract for each input.
A borrowed reference and a managed result can have the same physical type.
For a dispatch window, the [operation selector](../runtime/runtime-bindings.md#managed-runtime-services) determines the ownership of the payload.
Raw runtime bodies have no implicit transfers.

The [FPAS signature check](../../../../src/fpas/compiler/compiler/metadata/runtimeentries.fpas) and
[module verifier](../../../../src/fpas/compiler/compiler/ssa/moduleverify.fpas) use the same catalog.
The check covers SDK defaults, archived signatures and application overrides.
Keep the rows in entry ID order. Both stages use the same checks.

## Verification

The [SSA verifier](../../../../src/fpas/compiler/compiler/ssa/verify.fpas) checks the structure before planning.
The [ownership check](../../../../src/fpas/compiler/compiler/ssa/ownership/check.fpas) replays the plan forwards.
It checks reads before moves, the final local uses, cleanup rules and the state at each successor.
A plan failure reports `FP9001` with the routine and the failing block, operation or edge.
The [graph tests](../../../../tests/fpas/compiler/unit/ssaownership.fpas) check valid plans and exact failure locations.

## Count audit

The [test audit](../../../../tests/fpas/compiler/unit/ownership/audit.fpas) compares two views of a small test heap.
One view counts events. The other enumerates initialized frame slots, globals, runtime tables, foreign holds and object fields.
The audit counts duplicate fields separately. It checks reachability from roots in a separate pass.
Reusing an address creates a new allocation identity.

The [audit tests](../../../../tests/fpas/compiler/unit/ssaownershipcounts.fpas) apply a constructor plan to the model and inject incorrect counts and slots.
They also cover weak promotion, cycles, address reuse and teardown.
The model uses test counters.
The [native audit](native-heap.md#audit) checks the real header counts in programs built with the published compiler.
