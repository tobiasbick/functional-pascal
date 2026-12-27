# Atomic benchmarks

Use [shared cells](../../std/execution/atomics.md) when a worker needs one synchronized integer.
A ticket counter checks the result of every read-modify-write.
The scheduler, filesystem and audio tests measure larger operations that also use [atomic memory](atomics.md).

## Method

The runs used x86-64 Windows and Linux in WSL on one AMD Ryzen AI 9 HX PRO 370.
Each system ran the native SDK and executables on its own filesystem.
Compare columns within one operating system. The Linux times include the effects of virtualization.

Each pair used the same release inputs. Two warmup pairs preceded 15 measured pairs.
The first executable alternated on each pair. The tables give the median ± median absolute deviation.
A win means that the second implementation had a lower measurement in that pair.
The timing runs used no profiler. A small difference within the spread does not establish a speedup.
The SDK baseline for the application and compiler comparisons was revision `a00ab8676`.

## Counter kernels

Build the [counter project](../../../../benchmarks/fpasm/atomics.fpasproj) from the repository root.
Use the Windows executable suffix on Windows.

```sh
bin/fpas build --release benchmarks/fpasm/atomics.fpasproj .temp-data/counter
.temp-data/counter --measure
.temp-data/counter atomic-fpasm --quick --shared
bin/fpas build --release benchmarks/runner/benchmarks.fpasproj .temp-data/bench
.temp-data/bench --only atomics --quick
```

The [caller](../../../../benchmarks/fpasm/atomics.fpas) issues tickets from zero and checks both the final count and the sum `N * (N - 1) / 2`.
All six variants yield `130816` for the 512 tickets of a quick run.
The [runner](../cli/benchmarks.md) uses one worker per counter row. Use `--shared` on the counter executable to run a single case with four threads.

The [FPASM kernels](../../../../benchmarks/fpasm/atomics/kernel.fpasm) use fetch-add and a strong compare-and-exchange loop.
A failed comparison supplies the next expected value. Both retry loops issue a CPU pause.
The following labels omit the `atomic-` prefix.

| Label | Operation |
| --- | --- |
| `mailbox` | Receive the only token, increment it and put it back in a capacity-one mailbox. |
| `fpas`, `fpasm` | Increment the same type of managed cell with `FetchAddU64` or `atomic.fetch_add`. |
| `raw` | Increment one aligned word with `Runtime.Memory.AtomicFetchAddU64`. |
| `cas-fpas`, `cas-fpasm` | Retry the same conditional increment in FPAS or FPASM until it succeeds. |

The `--measure` mode uses [alternating samples](../../../../benchmarks/fpasm/timing.fpas).
Each mailbox pair issues 4,096 tickets per side. All other pairs issue 524,288 per side.
One worker runs the loop directly. Four workers split the same count equally.
The shared timer starts after all four threads report ready and includes their release and joins.
Initialization, allocation and the final checks are outside the timed interval.

### Elapsed nanoseconds per batch

| Threads | First | Second | Windows first | Windows second | Wins | Linux first | Linux second | Wins |
| ---: | --- | --- | ---: | ---: | ---: | ---: | ---: | ---: |
| 1 | mailbox | fpasm | 1,537,100 ± 12,500 | 22,100 ± 100 | 15/15 | 1,860,352 ± 150,446 | 23,925 ± 2,024 | 15/15 |
| 1 | fpas | fpasm | 2,779,800 ± 1,100 | 2,781,500 ± 5,000 | 6/15 | 2,842,723 ± 29,416 | 2,870,346 ± 45,747 | 5/15 |
| 1 | raw | fpasm | 2,710,200 ± 2,600 | 2,711,800 ± 2,700 | 4/15 | 2,820,762 ± 25,429 | 2,867,050 ± 33,362 | 5/15 |
| 1 | cas-fpas | cas-fpasm | 2,818,100 ± 2,900 | 2,823,100 ± 4,000 | 3/15 | 2,960,736 ± 33,965 | 2,948,303 ± 30,187 | 8/15 |
| 4 | mailbox | fpasm | 41,772,700 ± 1,082,300 | 344,400 ± 31,300 | 15/15 | 144,677,470 ± 12,411,403 | 2,557,406 ± 338,524 | 15/15 |
| 4 | fpas | fpasm | 7,887,100 ± 746,400 | 7,443,000 ± 740,900 | 8/15 | 10,223,100 ± 1,382,649 | 9,722,236 ± 750,833 | 6/15 |
| 4 | raw | fpasm | 6,591,300 ± 291,600 | 6,926,300 ± 295,000 | 6/15 | 9,359,574 ± 595,223 | 9,767,698 ± 768,900 | 5/15 |
| 4 | cas-fpas | cas-fpasm | 18,050,000 ± 1,749,600 | 20,330,600 ± 2,975,700 | 5/15 | 24,087,253 ± 1,648,689 | 24,425,961 ± 2,491,328 | 9/15 |

The mailbox comparison measures the cost of transferring a token through a queue.
The cell only needs to update one integer. It wins all 15 pairs at both thread counts.
The checked FPAS and FPASM loops have similar single-thread times.
Four threads contend for the same cache line. Fetch-add takes less time than a conditional retry loop in this workload.

Disassembly of both release targets shows `LOCK XADD` for both fetch-add loops and `LOCK CMPXCHG` for both conditional loops.
The managed address is the object base plus 80 bytes. A retry executes `PAUSE`.
The [encoding checks](../../../../tests/native/fpasm/encoding.fpas) also check 32-bit operands, `XCHG` and `MFENCE`.

## Scheduler and I/O workers

Build the same projects with each SDK. Keep the output paths separate.

```sh
bin/fpas build --release benchmarks/runtime/lifetimes.fpasproj .temp-data/traffic
.temp-data/traffic traffic-shared-1
.temp-data/traffic traffic-shared-4
bin/fpas build --release benchmarks/std/io/workers.fpasproj .temp-data/workers
.temp-data/workers --details
```

The [traffic workload](../../../../benchmarks/runtime/lifetimes/traffic.fpas) sends 16,384 packets with a shared payload through a queue of capacity 32.
Measure process start through exit without `--details` and check `checksum=134225920`.
The wake policy pair keeps the atomic progress and cancellation words on both sides.
Its first executable always takes the condition lock and broadcasts.
The second uses [the two registration bits](atomics.md#scheduler-notifications).

The [worker project](../../../../benchmarks/std/io/workers.fpasproj) uses four tasks.
Each [task](../../../../benchmarks/std/io/workers.fpas) lists a directory with 256 files 96 times.
Check `checksum=98304`. The measured interval excludes file creation, one preliminary listing and cleanup.
Each directory entry requires a check for cancellation.

### Elapsed milliseconds

| Measure | Windows base | Windows current | Wins | Linux base | Linux current | Wins |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| One producer | 43.280 ± 1.499 | 41.764 ± 2.575 | 10/15 | 237.102 ± 25.693 | 235.501 ± 31.277 | 8/15 |
| Four producers | 40.181 ± 0.416 | 37.462 ± 1.303 | 14/15 | 480.275 ± 12.723 | 420.195 ± 14.556 | 15/15 |
| Four producers, wake policy only | 39.664 ± 0.961 | 37.571 ± 1.363 | 13/15 | 500.238 ± 17.220 | 437.112 ± 16.102 | 15/15 |
| I/O workers | 56.712 ± 2.359 | 54.720 ± 1.921 | 10/15 | 113.925 ± 3.485 | 113.364 ± 3.146 | 5/15 |

The four-producer comparison improves on both platforms. Skipping unnecessary broadcasts accounts for much of the difference.
With one producer the effect is smaller. The I/O pairs show no consistent gain across systems.
The baseline spread on each system exceeds the difference between medians.
The worker now observes cancellation without taking the entire pool lock for each entry.
Admission, reply collection and slot reuse still use the lock.

## Audio session

Use the [simulated playback benchmark](../../std/audio/benchmark.md#measure-playback) with the same generated stereo WAV on both systems.
Check 301 commands, 77,056 frames and zero starved frames in every run.
The simulation includes mixing, stream decoding and command delivery. It does not measure a hardware audio device.
The audio-only rows use one compiler and runtime for both executables.
Supply the baseline SDK's `std` directory with `--std-root` to build the first executable for those pairs.

Times are milliseconds. Peak resident memory is in MiB.
Command processing measures the worker's elapsed time in command handlers. It is part of the playback time.

| Measure | Windows base | Windows current | Wins | Linux base | Linux current | Wins |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Wall time | 333.696 ± 1.888 | 329.305 ± 3.318 | 13/15 | 1176.133 ± 42.203 | 1025.473 ± 39.406 | 14/15 |
| CPU time | 437.500 ± 46.875 | 437.500 ± 62.500 | 7/15 | 1615.114 ± 56.512 | 1396.685 ± 56.989 | 14/15 |
| Command processing | 4.396 ± 0.497 | 3.396 ± 0.386 | 14/15 | 97.562 ± 6.920 | 77.946 ± 4.459 | 13/15 |
| Peak resident memory (MiB) | 15.023 ± 0.027 | 15.070 ± 0.035 | 2/15 | 10.922 ± 0.063 | 10.859 ± 0.004 | 10/15 |
| Wall time, audio changes only | 340.592 ± 8.742 | 329.828 ± 1.871 | 15/15 | 1103.770 ± 22.441 | 1012.529 ± 26.596 | 15/15 |
| Commands, audio changes only | 5.673 ± 1.470 | 3.302 ± 0.266 | 15/15 | 88.639 ± 2.690 | 78.181 ± 1.813 | 14/15 |

The command handlers spend less time on reservations. The owner and worker retain the payload and event queues.
[Reservation tests](../../std/audio/testing.md) verify capacity, rollback, unread rejections and shutdown.

## Compiler and memory

Build the [unchanged byte search](../../../../benchmarks/fpasm/search.fpasproj) with both SDKs.
Pass `--cache-max-mb 0` and use an empty `--cache-dir` for each timed build.
Start the timer before compiler launch and stop it at process exit.
Run the resulting executable with `--check` outside the timed interval. It must print `Byte search passed.`

Measure peak resident memory in separate pairs with the build cache disabled.
On Windows, read the compiler process's peak working set every 2 ms until it exits.
The last sample can miss an increase immediately before exit.
On Linux, use the maximum resident set size from `/usr/bin/time -f %M`. Convert KiB to MiB.

| Measure | Windows base | Windows current | Wins | Linux base | Linux current | Wins |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Cold build (ms) | 593.470 ± 6.662 | 602.458 ± 7.103 | 4/15 | 618.608 ± 7.987 | 620.847 ± 7.969 | 9/15 |
| Peak resident memory (MiB) | 133.172 ± 0.004 | 133.117 ± 0.004 | 12/15 | 146.578 ± 0.121 | 139.078 ± 0.055 | 15/15 |

On Windows the median cold build took 9.0 ms longer (1.5%). On Linux the difference is smaller than the spread of either series.
The peak resident set is similar on Windows. The Linux compiler uses 7.5 MiB less at the median for this project.

See the [FPASM tests](fpasm-tests.md) for diagnostic, lifetime, instruction and contention checks.
