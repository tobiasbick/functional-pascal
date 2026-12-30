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

## Delivered status

Implemented and verified natively on `windows-x86_64` and `linux-x86_64` (WSL2 Ubuntu):

- **7.1 and 7.2 [Std.Test.Property](../../pascal/std/test/property.md)**:
  Implemented reproducible property generation with private sub-units `Choices`, `Shrink`, `Record`, and `Process`.
  `DeriveCaseSeed` hashes little-endian `GeneratorVersion`, `RootSeed`, UTF-8 `TestName` length and bytes, and `CaseIndex` with `Std.Crypto.Hash.Sha256`.
  Supports bounded `uint64`/`int64` (full 64-bit ranges), booleans, byte arrays, surrogate-free Unicode scalars, UTF-8 and ASCII strings, options, arrays, records, and operation sequences with explicit depth, length, and choice budgets.
  Replay consumes recorded choices without consulting `Std.Math.Random` and rejects missing (`Truncated`), extra (`ExtraChoices`), and incompatible (`IncompatibleChoice`) choices with exact indices.
  `Shrink.Reduce` preserves `Original` unchanged, shrinks grouped spans, binary chunks, length prefixes, and scalar values toward `0` or `Low` under strict `(Length, ValueComplexity)` ordering, rechecks preconditions, locks onto the exact `FailureLabel`, and caps attempts at `MaxShrinkSteps`.
  `Record` stores format version `1` JSON (`DefaultMaxJsonBytes = 262144`) with base-10 decimal strings for all `uint64` fields; `Process.ConfirmInFreshProcess` confirms reduced failures in a fresh child process and separates `Confirmed`, `Inconsistent`, and `RuntimeFault`.
  `ReplayCases` integrates saved recordings with `@Test.Theory`, `fpas test --filter`, and `--json`.
- **7.3 [Std.Test.Simulation](../../pascal/std/test/simulation.md)**:
  Implemented explicit, non-global simulation interfaces with private sub-units `Clock`, `Random`, `Files`, `Network`, and `Scheduler`.
  Covers independent wall rollback and monotonic timers (FIFO on equal deadlines), recorded/faultable randomness, visible vs durable files with partial writes, `DiskFull`, one-shot rename/sync failures, and restart recovery, paired network endpoints with fragmentation, delay, backpressure, half-close EOF, reset, and timeout, and single-step scheduling with explicit tie recording, cancellation, stall detection, step/time budgets, and `UnsupportedHostCall`.
- **7.4 Applied to earlier phases** ([earlierphases.fpas](../../../tests/fpas/std/testing/earlierphases.fpas)):
  Verified binary cursor preservation and `Hex`/`Base32`/`Base64` round-trips, `Trace` parent ID preservation under reordered completion, `Csv`/`JsonLines`/`Xml`/`Toml`/`Yaml` chunk-boundary invariance, `Deflate`/`Zlib`/`Gzip`/`Zstd` aggregate output limits and safe failing `Tar`/`Zip` extraction, `BigInt` truncating division and `BigFraction` canonical reduction laws, and `Mutex`/`Semaphore`/`Tasks.WaitAny` waiter cleanup and exact-once permit return.

### Model limits and host comparison

- `LiveVsSimulatedFileOpsAndClockOps` ([testing.fpas](../../../tests/native/testing/testing.fpas)) executed the same directory/write/read/rename/exists/delete sequence against `LiveFileOps` (scoped to a temp directory) and `SimFiles` with identical logs, and verified monotonic progression for both `LiveClockOps` and `CellClockOps`.
- `CrossWorkerPinnedJsonReplay` replayed the same pinned version-1 JSON recording on 1-worker and 4-worker `Tasks.Run` with identical choice sequences and `FailureLabel` on both Windows and Linux.
- `SimFiles`, `SimNetwork`, and `SimScheduler` model only the operations under test; OS filesystem locks, power-loss durability, real TCP timing, and multi-thread scheduling remain covered by native tests under `tests/native/`.

### Test verification

| Target | Command / suite | Result |
| --- | --- | --- |
| Windows x86-64 | `bin\fpas.exe test tests\fpas\std\testing-tests.fpasproj` | `30 passed, 0 failed` |
| Windows x86-64 | `bin\fpas.exe test tests\native\native-tests.fpasproj --filter Tests.Native.Testing` | `7 passed, 0 failed` |
| Windows x86-64 | `bin\fpas.exe test tests\fpas\compiler\unit\compiler-tests.fpasproj --filter docs/pascal/std/test` | `1 passed, 0 failed` (`3453 ms`) |
| Windows x86-64 | `.\build.ps1 test --all` | CTest `8/8` (`21.99 sec`), workspace check `210 s`, `4220 passed, 2 failed` (transient timeout `EmitterChecksBufferLimitsAndSsaModule` passed solo in `37797 ms` with `--jobs 1 --timeout-ms 180000`; expected dev-vs-release `PublishedCompilerReproducesItself` `229828 ms`) |
| Linux x86-64 (WSL2) | `./bin/fpas test tests/fpas/std/testing-tests.fpasproj` | `30 passed, 0 failed` |
| Linux x86-64 (WSL2) | `./bin/fpas test tests/native/native-tests.fpasproj --filter Tests.Native.Testing` | `7 passed, 0 failed` |
| Linux x86-64 (WSL2) | `./bin/fpas test tests/fpas/compiler/unit/compiler-tests.fpasproj --filter docs/pascal/std/test` | `1 passed, 0 failed` (`3369 ms`) |
| Linux x86-64 (WSL2) | `./build.sh test --all` | CTest `8/8` (`9.45 sec`), workspace check `136 s`, `4238 passed, 1 failed` (only expected dev-vs-release `PublishedCompilerReproducesItself` `161179 ms`, zero timeouts) |

### Benchmarks (`benchmarks/runner/benchmarks.fpasproj -- --only testing --iterations 3 --warmup 1`)

All 6 cases produced identical allocation counts, peak heap, native memory, and checksums (`776895767` total) on Windows (`1.3 MiB` binary) and Linux (`1.3 MiB` binary):

| Case | Win Median | Win CPU | Win RSS | Win Alloc | Allocs | Linux Median | Linux CPU | Linux RSS |
| --- | --- | --- | --- | --- | --- | --- | --- | --- |
| `prop-gen-int` | `103.656 ms` | `109.375 ms` | `11.4 MiB` | `27.4 MiB` | `258288` | `102.959 ms` | `102.045 ms` | `7.9 MiB` |
| `prop-gen-text` | `62.677 ms` | `62.500 ms` | `11.6 MiB` | `10.7 MiB` | `97689` | `62.185 ms` | `61.551 ms` | `8.0 MiB` |
| `prop-shrink` | `131.286 ms` | `125.000 ms` | `11.9 MiB` | `33.4 MiB` | `321930` | `87.228 ms` | `86.626 ms` | `8.0 MiB` |
| `prop-replay-json` | `134.030 ms` | `125.000 ms` | `12.5 MiB` | `34.3 MiB` | `343955` | `230.319 ms` | `229.511 ms` | `8.4 MiB` |
| `sim-clock-sched` | `34.935 ms` | `31.250 ms` | `7.3 MiB` | `4.3 MiB` | `41849` | `26.872 ms` | `25.935 ms` | `3.2 MiB` |
| `sim-files-net` | `44.640 ms` | `31.250 ms` | `11.6 MiB` | `8.7 MiB` | `99856` | `48.164 ms` | `47.195 ms` | `8.0 MiB` |

### Remaining limits

- Properties that will be shrunk must return `Verdict.Reject(...)` on `Error(_)` from `Next*` calls rather than calling `.Unwrap()`, because shrinking probes choice deletions (`Truncated(Index)`).
- Independent per-choice shrinking can stop at local minima (for example, `[20, 20]` for sum >= 40) when value cannot be transferred across choices in one step.
- Replay JSON uses `formatVersion = 1` with decimal strings for `uint64` fields; `fpas test` integrates replay via `@Test.Theory` and `Property.ReplayCases` without a dedicated CLI `--replay` flag.
- See [language-gaps.md](../language-gaps.md) for `FP3061` mutable closure capture limitations when adapting stateful `var` records to `Simulation.FileOps`.
