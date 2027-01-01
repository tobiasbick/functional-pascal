# Phase 1. Resource ownership and recovery

Start with the [open library gaps](../std-gap.md). Establish a reliable lifetime model before introducing more adapters.
Use the [resource rules](../../pascal/language/error-handling/resources.md) as the baseline.

## 1.1. Preserve owned results during error conversion

The [language gap](../language-gaps.md#owned-resource-error-mapping) prevents a caller from changing the error family while transferring an owned success value.
The [log sink](../../../src/fpas/std/diagnostics/log/sink.fpas) checks a path and opens it again to construct a session.
The second open can fail after the first succeeds.

1. Reproduce the constraint with one owned handle, two error families and a counted release routine.
   Include a success return, conversion failure, early return and postcondition check.
2. Evaluate a single consuming error conversion using existing syntax. Specify which binding loses ownership on success.
   The mapper must receive only the error. A successful transfer must invalidate the source.
3. Define non-consuming postcondition inspection separately. Reject copies, escaping borrows and a second transfer.
   Preserve diagnostics for unsafe uses covered by `FP3064`, `FP3065` and `FP3066`.
4. Check the rule in the semantic driver and pass the transfer decision to lowering.
   If existing syntax cannot express the rule, document the blocker before changing the language.

## 1.2. Open each log destination once

- Validate [log options](../../pascal/std/diagnostics/log.md) before touching the destination.
  Acquire the final writable handle once. Map an open failure to the log error family.
- Preserve append, creation, truncation and link policies. Distinguish an exclusive create attempt from reopening a successful handle.
- Construct the session around that handle. Release it if any later initialization fails.
  Report flush failures before disposal and stop pending writers during shutdown.
- Inject path replacement after acquisition. Verify that writes still reach the acquired file.
  Record the successful open count and verify that a failed open returns an expected error.

## 1.3. Recover shared memory after a peer exits

The [shared memory protocol](../../pascal/std/memory/shared.md#memory-ordering-and-turn-ownership) can retain a writing or reading turn after process exit.
A timeout alone cannot distinguish a slow process from a dead one.

1. Reproduce both exits with separate processes. Stop the writer before publication and the reader before release.
2. Compare closing the affected session with creating a new generation under a new name.
   Prefer explicit replacement when the host cannot establish peer identity and termination.
3. Define who may initiate replacement, how peers acknowledge the generation and when old mappings can close.
   Discard unpublished bytes. Report uncertain delivery if the reader exited after receiving a message.
4. Test delayed peers, stale handles, simultaneous recovery, a second crash during recovery and ordinary close.
   Verify that an old generation cannot publish into the replacement.

## 1.4. Establish the remaining baselines

| Measurement or decision | Follow-up |
| --- | --- |
| Count copies and allocations when a callback crosses a unit boundary | [Phase 2](02-functional.md) |
| Record JSON generator exclusions and schema validation behavior | [Phase 5](05-serialization.md) |
| Measure owned row allocations in `sqlite-stream-read` | [Phase 8](08-databases.md) |
| Measure large integer products, inspect the math directory warning and save a paired shrinking case | [Phase 10](10-algorithms.md) |

## Acceptance

- Each acquired handle has one release. Clean and cached compiler checks agree on legal and illegal transfers.
- Logging does not probe and reopen a successful destination. Test append and truncate under concurrent path changes.
- A stopped peer cannot cause partial delivery. A live slow peer retains its turn until completion or explicit session closure.
- Record recovery behavior and unresolved host limits for each native target.

[Roadmap](README.md) · [Verification](verification.md)
