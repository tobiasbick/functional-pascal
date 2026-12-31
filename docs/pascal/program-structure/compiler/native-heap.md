# Native heap

FPAS uses Perceus-style automatic reference counting (ARC) on a nonmoving heap.
Stage 1 and the published compiler use the same FPAS runtime.
The [ownership plan](native-ownership.md) determines which values a compiled routine must keep alive.
The published compiler emits [direct count operations](native-ownership.md#direct-reference-operations) for ordinary strong SSA values.
The runtime also tracks references in native storage and in Stage 1 frames.

## Reference counts

Each allocation starts with one construction hold.
An ordinary heap constructor can transfer its construction hold directly to the result after it counts the fields.
Each initialized strong field and each live reference location contributes one hold.
Two fields that point to the same value contribute two holds.
A scalar, a raw address and the target of a weak cell contribute none.

The [object header](native-layout.md#frames-objects-and-owners) stores the strong count, pending list link and deferred drop count.
The [count operations](../../../../src/fpas/runtime/native/runtime/heap/counts.fpas) check for overflow, underflow and attempts to revive dead objects.
A pending object can have several drops but only one list entry.

When every incoming reference has a count, the last direct drop can release an object immediately.
The [release loop](../../../../src/fpas/runtime/native/runtime/heap/reuse.fpas) follows counted children iteratively.
It defers a child that can still have an implicit reference.

The [heap policy](../../../../src/fpas/runtime/native/runtime/heap/policy.fpas) checks the pending work when live storage grows by 4 MiB.
A weak observation, a worker handoff or a heap limit can force an earlier commit.
The [transfer code](../../../../src/fpas/runtime/native/runtime/heap.fpas) runs the following steps with workers paused.

1. Acquire implicit frame holds and the final fields of each pending object.
2. Apply pending drops for the previous frame holds, replaced fields and construction holds.
3. Put objects with zero strong references on the release list.
4. Release their children iteratively until no more counts reach zero.
5. Clear weak cells and unlink dead mailbox candidates before reusing storage.
6. Resolve [mailbox cycles](#cycles) and schedule the implicit frame holds for the next transfer.

This order also works when a replacement uses part of the old value.
An unchanged object keeps its outgoing references between commits.
The normal release path does not walk allocation pages.

At shutdown, FPAS drains the owner lists and releases the global, intern and foreign pin tables.
The last commit must leave zero managed bytes and no pending releases.
The [chain test](../../../../tests/native/arc/chain.fpas) drops 100,000 links without recursive calls.

## Frame holds

The [frame visitor](../../../../src/fpas/runtime/native/runtime/arc.fpas) reads the active [stack maps](native-backend.md#stack-maps) and the reference flags of pinned slots.
It skips direct slots during transfers. The independent audit includes them.
The C11 backend uses the reference flags for its initialized slots.
Frame objects hold references through their fields. Their addresses are valid only on the owning frame chain.

Each active or suspended execution publishes its frames, borrows, owner lists and failure value.
Generated global stores count each reference directly unless a place can change the mutable slot.
The [intern table](../../../../src/fpas/runtime/native/runtime/interning.fpas) retains each inserted value and retires the previous one.
The visitor accounts for the remaining global slots and [foreign pins](../../../../src/fpas/runtime/native/runtime/foreign/pins.fpas).
Temporary frames protect values during construction, callbacks and cleanup.
The [suspended borrow test](../../../../tests/native/runtime/suspended_borrow_arc.fpas) checks task handoff and unwind.

## Strong fields

The [field visitor](../../../../src/fpas/runtime/native/runtime/heap/edges.fpas) uses the object kind and [reference metadata](native-layout.md#object-kinds).
It counts initialized array elements, selected record fields, variant payloads and closure captures.
A dictionary snapshot owns its base and each stored reference replacement.
A flat dictionary owns its reference keys and values.

Before the first change to a published object, the [field writer](../../../../src/fpas/runtime/native/runtime/objects.fpas) schedules drops for the old fields.
The next commit acquires the final fields once, even after several writes.
Bulk updates and worker result publication follow the same rule.
The [scheduler lock](../../../../src/fpas/runtime/native/runtime/tasks/threads.fpas) protects the first change without pausing the writer.
A callback result stays in the running worker until the [store](../../../../src/fpas/runtime/native/runtime/tasks/stack.fpas) publishes it.
An ARC commit waits for that worker to reach a safepoint.
The [collection fixture](../../../../tests/native/runtime/collection_arc.fpas) checks dictionary snapshots, array slices and borrowed writes.

## Exclusive values

A consuming update can change a uniquely held object in place.
The compiler invalidates the reuse flag when a value can acquire another alias.
The [update entry points](../../../../src/fpas/runtime/native/runtime/abi/values.fpas) pass the object to the operation.
The [uniqueness check](../../../../src/fpas/runtime/native/runtime/heap/uniqueness.fpas) can restore the permission when one direct owner remains.
A field in a shared parent does not establish exclusive access.
Weak observations, scoped ownership and dictionary snapshots restrict reuse.

When a reference can still be implicit, the only active execution can settle pending transfers locally.
This check skips worker handoff and cycle detection. It cannot pause another execution.
If it cannot prove uniqueness, it copies the changed path.
An array append checks capacity before it requests this transfer. A full array needs a copy even if it has one owner.
The [chunked writer test](../../../../tests/native/arc/full_array.fpas) checks that the first append to each empty buffer needs no transfer.
An unchanged field or array element can keep the original object.
The [constructor reuse rules](native-ownership.md#constructor-reuse) also allow a new value to occupy a compatible block after its last read.
The [update routines](../../../../src/fpas/runtime/native/runtime/updates.fpas) and
[dictionary operations](../../../../src/fpas/runtime/native/runtime/dictionaries.fpas) keep earlier versions valid.
The [value tests](../../../../tests/native/runtime/exclusive_values.fpas) check aliases and [recovered uniqueness](../../../../tests/native/runtime/memorytests.fpas).

## Allocation

The [allocator](../../../../src/fpas/runtime/native/runtime/heap/allocation.fpas) uses 64 KiB [pages](../../../../src/fpas/runtime/native/runtime/heap/pages.fpas) for objects up to 4,096 bytes.
Each page has one slot size, a bump pointer, a free list and an allocation bitmap.
Workers and the shared allocator use the same routine to take a slot and update the bitmap and live byte count.
A full shared page moves to the full list immediately.
A worker keeps its page until handoff.
A release returns the slot immediately to its page.
The [page directory](../../../../src/fpas/runtime/native/runtime/heap/pagedir.fpas) removes empty pages and can retain them for reuse.

[Large objects](../../../../src/fpas/runtime/native/runtime/heap/largeobjects.fpas) have two list links in a 16-byte prefix.
The directory spreads consecutive page addresses over the table so that a lookup for an absent page can stop at an empty slot sooner.
The [address index](../../../../src/fpas/runtime/native/runtime/index.fpas) resolves small slots inline from 64 KiB page metadata without division and hashes large objects in `HeapBuckets`.
`Index.CacheSlot` computes the shared `HeapLookupCache` bucket across `Index`, `Objects`, `Arc`, and `Heap.Allocation`.
The runtime invalidates the matching cache entry before it releases the storage.
The [allocator tests](../../../../tests/native/runtime/allocator.fpas) check page reuse, large objects and byte limits.

## Worker pages

[Worker-local allocation](../../../../src/fpas/runtime/native/runtime/heap/local.fpas) keeps one private page per active size class.
New objects join the pending list on that page.
When a worker returns a page, the runtime transfers the list and the byte count to the shared heap.
Before a commit, all workers return their pages under the scheduler gate.
The [worker test](../../../../tests/native/runtime/worker_allocator_arc.fpas) checks this handoff with and without a heap limit.

## Cycles

A mailbox can hold a message that refers back to the same queue, including through a closure or another mailbox.
The first queued delivery registers the [mailbox table](../../../../src/fpas/runtime/native/runtime/tasks/mailboxes.fpas) without taking a strong reference.
The last receive removes it. Empty tables require no cycle check.

[Trial deletion](../../../../src/fpas/runtime/native/runtime/heap/cycles.fpas) subtracts the internal edges of the candidate graph from temporary counts.
Nodes with external holds protect their descendants.
The runtime detaches the remaining components and releases their outgoing holds.
Closing a reachable mailbox preserves its queued messages.
The [cycle test](../../../../tests/native/arc/cycles.fpas) checks self-references and two linked mailboxes.

## Weak references

The [weak intrinsics](../../../../src/fpas/compiler/compiler/lowering/expressions/intrinsics/weakintrinsics.fpas) operate on shared cells.
A [weak cell](../../../../src/fpas/runtime/native/runtime/weak.fpas) does not own its target.
An empty cell stays empty. An initialized direct slot can prove that a target is alive under the scheduler gate.
Otherwise the runtime settles pending drops before promotion.
It uses a shared commit when another execution or a nonempty mailbox can affect the result.
The runtime removes dead cells and expired targets from the weak list before it recycles their storage.
`Weak.Pin` checks the source cell again after allocation or commit and retires an unused result when the target expires during the commit.
A successful promotion acquires a strong hold before publishing the result.
If the target has died, all copies share the empty cell.
Each later read returns `None` without allocating an array or scanning the weak list.
A scalar without a heap allocation stays available.
The [weak reference fixture](../../../../tests/native/runtime/weak_arc.fpas) checks [Std.Memory](../../std/memory.md) with live and expired targets.
The [ARC tests](../../../../tests/native/runtime/memorytests.fpas) run the fixture under a heap limit and in stress mode.

## Heap settings

Set the variables in the environment of the native executable.
The [settings parser](../../../../src/fpas/runtime/native/runtime/heap/settings.fpas) reads the managed byte limit.

| Variable | Effect |
| --- | --- |
| `FPAS_NATIVE_ARC_LIMIT` | Limit managed bytes. Use a positive integer with an optional `KiB`, `MiB`, `GiB` or `TiB` suffix. |
| `FPAS_NATIVE_ARC_STRESS` | Commit before each managed allocation. |
| `FPAS_NATIVE_ARC_AUDIT` | Check strong counts, weak targets and live bytes at each commit. |
| `FPAS_NATIVE_ARC_STATS` | Write one line of heap statistics to standard error at shutdown. |

The allocation path commits pending drops before it reports `Native heap limit exceeded`.
The limit excludes raw storage, allocator metadata and unused page capacity.
During failure cleanup, the runtime permits the allocations that release routines need.

The statistics line starts with `native-arc`.
It gives the number of shared commits, live bytes, peak managed bytes and frame slot visits.
The fields `recovered`, `reused` and `settles` count restored write permissions, reused constructor blocks and local transfers.
The last field identifies the FPAS heap implementation.

## Audit

The optional [count audit](../../../../src/fpas/runtime/native/runtime/heap/audit.fpas) runs after the release lists are empty.
It counts roots and initialized strong fields independently of the transfer operations.
It then compares each count with the value in the header.
Only audit mode enumerates every allocated slot.

The [SDK tests](../../../../tests/native/runtime/serialarc.fpas) run the [serial fixture](../../../../tests/native/arc/serial.fpas) and the cycle test under stress.
They also build a private runtime with an extra construction hold.
The audit must report the mismatch before shutdown.
