# Lifetime benchmarks

Use the [benchmark runner](benchmarks.md#comparing-compilers) with `--only lifetimes`.
The [project](../../../../benchmarks/runtime/lifetimes.fpasproj) builds the [main program](../../../../benchmarks/runtime/lifetimes.fpas).
The main and serial programs use the same [workload units](../../../../benchmarks/runtime/lifetimes-units.fpasproj).
Each case runs in a new process. A failure stops the comparison.
Add `--only lifetimes-serial` to include the serial control program.
The program prints one stable checksum per case. The runner compares checksums across runs and compilers.

For event measurements, build the program separately. For example, on Linux, run these commands from the repository root.

```sh
bin/fpas build benchmarks/runtime/lifetimes.fpasproj .temp-data/lifetimes
.temp-data/lifetimes mvu-headless --details
.temp-data/lifetimes traffic-shared-4 --details
FPAS_PROFILE_OUTPUT=.temp-data/expired.json .temp-data/lifetimes unique-expired-4k
```

On Windows, use the corresponding `.exe` paths. You can also use the [profile command](profiling.md) for a single case.

```powershell
bin\fpas.exe build benchmarks/runtime/lifetimes.fpasproj .temp-data/lifetimes.exe
.\.temp-data\lifetimes.exe mvu-headless --details
bin\fpas.exe profile --output .temp-data/expired.json benchmarks/runtime/lifetimes.fpasproj -- unique-expired-4k
```

Use `--quick` for the [native tests](../../../../tests/native/benchmarks/benchmarks.fpas).
Keep the profiler off during latency and throughput measurements.

## Snapshots

[Array writes and nested records](../../../../benchmarks/runtime/lifetimes/snapshots.fpas) use 8,192 changed writes per array case.
The suffix `4k` or `8k` selects 4,096 or 8,192 elements of type `int64`.
Only element zero changes. The test checks the sum and the last element.

| Prefix | Second reference at the write |
| --- | --- |
| `unique-local` | The array stays local |
| `unique-expired` | A procedure stores the current version in a global record. Another procedure checks and clears it before the write |
| `unique-live` | The same record keeps the old version until after the write. The reader checks the old word before clearing it |

To measure copies, find the line for `Items[0] := I` in the profile of `Snapshots.Writes`.
The [array replacement path](../../../../src/fpas/runtime/native/runtime/aggregates.fpas) copies the full payload when it allocates a replacement.
Multiply the allocation count at this store by the payload size in bytes and divide by the number of writes.
Exclude the object header, the initial array and the record allocations.
Use both sizes to check the slope. Recheck the copy path if the implementation changes.

In `shared-ancestor`, two records reach the same 256-element array.
Forward a `var` argument twice and check the old and new words after each of 16,384 writes.
The quick cases use 64 writes each.

## Constructor reuse

The [constructor cases](../../../../benchmarks/runtime/lifetimes/constructors.fpas) rebuild a value 65,536 times. Quick mode uses 64 steps.

| Case | Check |
| --- | --- |
| `reuse-record` | Keep the seed and the third record. Check their numbers and the text field after the last step. |
| `reuse-array` | Keep the seed. Rotate three elements and increment the first element before moving it to the last position. |

Use `arcReused` to count [successful reuse](../compiler/native-ownership.md#constructor-reuse).
The first step must preserve the seed. The record case must also preserve the third value when it builds the fourth.
Compare `arcRecovered` in the snapshot cases separately. That counter measures write permissions.

## Recursive construction

The [recursive cases](../../../../benchmarks/runtime/lifetimes/recursive.fpas) apply 1,024 maps to the previous result.
`map-list` increments 128 links. `map-tree` increments 128 leaves under 127 forks.
Both cases check the final sum. Quick mode applies two maps to eight values.
Compare `arcReused`, allocations and elapsed time. The tree keeps one result across a second recursive call.

## Serial control

`read-wide` reads 4,096 distinct leaves 1,024 times after a single construction.
Quick mode reads 32 leaves four times.
The [serial project](../../../../benchmarks/runtime/lifetimes-serial.fpasproj) has a separate [entry point](../../../../benchmarks/runtime/lifetimes-serial.fpas).
It calls the same graph and MVU routines without importing the traffic cases.
Compare `serial-read-wide`, `serial-release-wide` and `serial-mvu-headless` with the corresponding cases in `lifetimes`.
The serial program can also omit worker polls and use inline frame setup.

## Last release

[Graph construction and release](../../../../benchmarks/runtime/lifetimes/graphs.fpas) use a single global root.
The builder and the reader return before the program clears this root.
The reader checks the sum of all links or children.

| Case | Shape |
| --- | --- |
| `release-list` | A chain of 65,536 links |
| `release-wide` | A branch with 65,536 distinct leaves |
| `release-repeated` | A branch with 65,536 references to the same leaf |

A normal run clears 16 roots. A quick run clears two roots of size 256.
The timed event is the root replacement. It includes direct releases during the store.
ARC can release the remaining graph in a later transfer.
Use `arcMs` to measure transfer time and `arcSettleMs` to identify its local part.

## Mailbox traffic

[The traffic cases](../../../../benchmarks/runtime/lifetimes/traffic.fpas) use a queue with 32 slots and one receiving thread.
Run `traffic-shared-1`, `traffic-shared-4`, `traffic-fresh-1` and `traffic-fresh-4`.
The suffix selects the number of producer threads. All producers reach a barrier before sending.
The receiver verifies distinct operating system thread identities at join.
Shared packets use one array of 32 words. Each fresh packet has its own array.
The receiver checks the payload ends, per-producer sequence and sum of packet numbers.

A normal run delivers 16,384 packets. A quick run delivers 64.
Divide the packet count by elapsed seconds for end-to-end throughput, including thread startup and join.
`full` counts offers that required a blocking send. It measures queue pressure.
The timed event starts before the offer and ends on receipt. It includes a possible wait for space.

## Queue cycles

In [queue-cycles](../../../../benchmarks/runtime/lifetimes/cycles.fpas), each of two closed queues holds a closure that reaches the other queue.
Both closures capture the same token. Keep a weak reference to the token.
Abandon 512 pairs in each of 16 rounds. Keep one separate pair reachable in each round.
After the last discarded token expires, check every discarded token.
Drain the retained pair in both directions and check its token.
A quick run uses eight pairs in each of two rounds.
The event time covers the pressure loop, including allocation. Use `arcNs` to isolate the time spent on ARC.

## Weak promotion

In [weak-promotion](../../../../benchmarks/runtime/lifetimes/promotions.fpas), a producer keeps each target through the first successful promotion.
After acknowledgement, the receiver tries again while the producer can release its reference.
Check the identity on every success. The number of second successes depends on scheduling.
Save the first cell and every 64th cell. After the producer exits, wait for expiration.
Allocate new targets of the same size with different values, then check every saved cell again.
The allocator can reuse addresses. A successful run alone cannot prove address reuse.
Use 4,096 tokens for a normal run and 64 for a quick run.

## Collection pressure

[The pressure loop](../../../../benchmarks/runtime/lifetimes/pressure.fpas) allocates up to 64 MiB of array payload per check.
Each step allocates 16 arrays of 64 KiB and keeps the last four.
`pressureMiB` is the sum of the steps. A zero value means that the witness had already expired.
Use the default heap settings. This bound is a test condition and gives no expiration guarantee to applications.

## Headless MVU

[The headless session](../../../../benchmarks/runtime/lifetimes/headless.fpas) posts messages in groups of four.
It retains a model snapshot for each group. Each update changes a 32-word history.
The program checks each old and new entry, the final sum and the empty queue.
A normal run processes 16,384 updates. A quick run processes 64.
The timed event is one `Mvu.Advance` call. There is no renderer or host I/O.

## Event timings

[The event reporter](../../../../benchmarks/runtime/lifetimes/observations.fpas) uses the monotonic clock.
With `--details`, the program prints the event count, nearest-rank percentiles and maximum in nanoseconds.
It sorts samples after the measured operations.
Use at least 10,000 events for latency comparisons. Use maxima for the small graph and pressure batches.
Keep the normal runner output and the event report separate.
