# Phase 7. Generated tests and deterministic simulation

Extend [Std.Test](../../pascal/std/test.md) with reproducible input generation and controlled host behavior.
Keep facts and theories as the entry point for the [test runner](../../pascal/program-structure/cli/testing.md).
Start with library calls inside an ordinary test.

## 7.1. Std.Test.Property

1. Define a property as a check over a generated value. Return success, rejection of an unsuitable input or a classified failure.
   Keep the test name and a stable failure label separate from the observed values.
2. Start with bounded integers, booleans, byte arrays and Unicode scalar strings.
   Compose generators for options, arrays, records and operation sequences. Cap recursion, length and total choices.
3. Derive a case seed from a root seed, stable test name and case index.
   Pin the generator version and choice order. Keep case selection independent of worker count and test discovery order.
4. Record each choice with its permitted range. Support replay without consulting [the random generator](../../pascal/std/math/random.md).
   Reject a missing, extra or incompatible choice with its index.
5. Limit successful cases and rejected attempts separately. Report an exhausted rejection budget as inconclusive.
   Include the seed, case index, count and failure label in the result.

## 7.2. Reduce and replay a failure

- Save the original recording before reduction. Recreate the fixture for each attempt.
- Remove contiguous groups of choices, shorten collections and reduce scalars toward their simplest permitted value.
  Recheck preconditions after every edit. Keep a candidate only if it reproduces the same failure label.
- Order candidates by choice count, then value complexity. Require strict progress and cap attempts.
  Keep the smallest confirmed recording if the search stops early.
- Repeat the reduced case in a fresh process. Flag inconsistent outcomes and retain the original evidence.
  Treat a runtime diagnostic or process failure separately from an ordinary failed property.
- Store a versioned [JSON](../../pascal/std/text/json.md) record with generator identity, choices, schedule and failure label.
  Reject incompatible versions. Use synthetic data and a size limit.
- Integrate replay with test filtering and machine-readable reports after the library path works.
  Keep an ordinary regression fixture for each confirmed defect.

## 7.3. Std.Test.Simulation

Pass explicit operations to the code under test. Implement live and simulated operations behind the same small interfaces.
Avoid process-wide replacement of clocks or file operations. Each test owns a fresh simulation.

| Service | Model | Faults and observations |
| --- | --- | --- |
| Clock | Independent wall and monotonic clocks, ordered timer queue | Wall clock rollback, equal deadlines, cancelled timer, time advance without sleeping |
| Random source | Recorded choices and fixed byte sequences | Exhausted input and unavailable source |
| Files | Directory entries, open handles, visible bytes and synchronized state | Partial writes, full volume, rename failure and restart before or after synchronization |
| Network | Paired endpoints, bounded queues and scheduled delivery | Fragmentation, delay, backpressure, half-close, reset and timeout |
| Scheduler | Ready actions, stable IDs and an explicit choice at each scheduling point | Cancellation before admission, competing completions and no runnable action |

Run one action at a time. Advance virtual time to the next event when no action is ready.
Record every tie decision. Bound steps and virtual time separately.
Distinguish a stalled model, an exhausted budget and a failed assertion.
Model only the operations under test. Run native scheduling and filesystem checks separately.

## 7.4. Apply the tools to earlier phases

| Target | Property or scenario |
| --- | --- |
| Binary and encoding | A failed read preserves its position. Every valid encoded value decodes to its input. |
| Diagnostics | Every finished child refers to the correct parent under reordered task completion. |
| Formats | Changing input chunk boundaries preserves the decoded value or the first invalid offset. |
| Compression and archives | Expansion obeys the aggregate limit. A failed extraction never changes an outside entry. |
| Exact arithmetic | Reconstruct the dividend from quotient and remainder. Check canonical fraction reduction. |
| System services | Cancellation removes waiters. A permit returns exactly once after each admitted operation. |

## Completion

Use deliberate failures in isolated fixtures to demonstrate reduction and replay.
Run a saved recording on both targets with different worker counts. Compare the sequence and failure label.
Check that unsupported host calls cannot escape the simulation silently.
Compare selected simulated traces with real host operations and document model limits.
Apply the [shared checklist](verification.md) before [phase 8](08-databases.md).
