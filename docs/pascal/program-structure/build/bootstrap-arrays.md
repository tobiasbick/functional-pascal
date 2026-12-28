# Array updates in the C bootstrap compiler

The [C bootstrap compiler](bootstrap-source.md) emits Stage 1.
Stage 1 builds the runtime archive and the Release compiler.
This page describes the bootstrap x64 code and its effect on those two builds.

## Buffer ownership

[JoinChunks](../../../../src/fpas/compiler/compiler/source/wire/stream.fpas) combines byte arrays in the archive writer.
An empty input produces an empty array.
One chunk needs no copy.
For multiple chunks, the routine fills one result buffer by index.

A general array replacement preserves the previous value.
If each write copies a buffer of `n` bytes, filling it copies `n²` bytes.
The [runtime archive writer](../../../../src/fpas/compiler/compiler/source/files/runtimearchive.fpas) joins the payload once.
It adds the eight-byte checksum prefix with one array concatenation.
The [wire benchmark](../cli/benchmarks.md#workloads) checks byte counts and decodes each row after encoding.

The [update analysis](../../../../src/bootstrap/codegen/x64/array_updates.c) checks verified instructions before x64 emission.
It only accepts a fresh array of unmanaged elements in a private slot.
The slot must lie outside the parameters and captures.
A constructor can append elements to its own buffer.

1. Count all reads, including argument and capture ranges.
2. Mark each branch or jump target.
3. Find a copy into a temporary, an indexed replacement in that temporary and a copy back.
4. Reject a sequence if a branch can enter its interior or if another instruction reads the temporary.
5. Reject all writes to the slot if any path can retain the array or supply another value.

The analysis checks the entire routine.
A snapshot near the end of one iteration can observe a write at the start of the next iteration.
An immediate length query or return through a temporary with one use cannot retain a snapshot across a later write.
A borrow, a closure, a call or storage in another aggregate prevents the optimization.
The analysis skips routines with task graphs because graphs have separate capture and result ranges.

The [emitter](../../../../src/bootstrap/codegen/x64/system.c) calls `fpn_array_update` for a proven write.
The [runtime](../../../../src/fpas/runtime/native/runtime/updates.fpas) checks bounds and [exclusive access](../compiler/native-heap.md#exclusive-values).
It can still copy a shared value.
Other writes keep `fpn_array_replace`.
For example, `Data[I] := Data[I] + 1` reads the same array before the write.
The analysis keeps the copy in this case.
Record updates keep `fpn_field_replace`.

## Reads and calls

[Object reads](../../../../src/bootstrap/codegen/x64/object_reads.c) use the [frame and object layout](../compiler/native-compiler.md#frame-and-object-layout).
The emitter reads array lengths, variant tags, fields and array elements directly.
It uses the storage width and sign of packed elements.
A record field always occupies a full word.
Null references and invalid indices take the runtime path.
An unsigned comparison also rejects negative indices.

The [routine emitter](../../../../src/bootstrap/codegen/x64/generate.c) can omit the runtime frame for a straight sequence of word operations.
The sequence must end in a return and need no managed roots, calls or cleanup.
This optimization excludes captures, parallel programs and instruction traces.
The profiler sees no separate frame for such a call.
Debug information or a custom runtime entry disables all three optimizations.

The [runtime exporter](../../../../src/bootstrap/output/runtime_source.c) emits a scalar C variable for each virtual register.
The [instruction writer](../../../../src/bootstrap/output/runtime_instructions.c) refers to those variables by name.
The host compiler can remove intermediate copies.
The [native build](../../../../cmake/native.cmake) uses `/MP` for independent C files with MSVC and a Visual Studio generator.
Set `CMAKE_BUILD_PARALLEL_LEVEL` before configuration to use the selected project parallelism without `/MP`.

## Verification

The [array tests](../../../../tests/bootstrap/arrays/updates.fpas) run the C bootstrap compiler and the Release compiler.
They check [repeated writes, snapshots, borrows and invalid indices](../../../../tests/bootstrap/arrays/update.fpas).
They also check [packed storage](../../../../tests/bootstrap/arrays/packed.fpas).
Separate tests override [indexed reads](../../../../tests/native/numerics/ssa_bounds_override.fpas) and [indexed writes](../../../../tests/bootstrap/arrays/override.fpas).
The allocation test uses two passes over 8,192 bytes.
Copying the array on each write allocates at least 128 MiB.
The test requires less than 1 MiB and checks for live allocations after cleanup.

Run the [bootstrap tests](bootstrap.md#verification-entry-points) and [distribution verification](distribution.md#verification) on each platform.
For comparisons between compilers, keep the same working directory.
Use the relative project path `src/fpas/compiler/fpas.fpasproj` from the bootstrap command.
An absolute project argument can change the image.
The [owner identifier](../compiler/native-compiler.md) also depends on the source directory.
Compare complete files, including that identifier.

## Chunk benchmark

The [benchmark](../../../../benchmarks/bootstrap/chunks.fpas) reproduces the byte loop in `JoinChunks`.
Its [project](../../../../benchmarks/bootstrap/chunks.fpasproj) includes a [monotonic clock](../../../../benchmarks/bootstrap/timer.fpas) that both compilers support.
Without arguments, the benchmark checks lengths 0, 1, 4,095, 4,096 and 4,097.
It also checks uneven groups of 127 bytes.
A CSV output path enables seven trials after one warm-up per case.
The payload doubles from 8,192 to 131,072 bytes.
Each size uses one chunk, two unequal chunks and chunks of up to 257 bytes.
The benchmark times only the joins and their loop.
For one chunk, it divides the time for 1,024 calls by 1,024 to resolve intervals below one clock tick.
The benchmark compares every result with an independent byte sequence.

After a full bootstrap, run these commands from the repository root.
Choose unused output names.

### Windows

```sh
New-Item .temp-data/boot -ItemType Directory -Force
.bootstrap/build/windows/runtime/Release/fpas-bootstrap.exe --std-root src/fpas/std benchmarks/bootstrap/chunks.fpas .temp-data/boot/chunks-c.exe
bin/fpas.exe build --release benchmarks/bootstrap/chunks.fpasproj .temp-data/boot/chunks-release.exe
.temp-data/boot/chunks-c.exe .temp-data/boot/chunks-c.csv
.temp-data/boot/chunks-release.exe .temp-data/boot/chunks-release.csv
```

### Linux and WSL

```sh
mkdir -p .temp-data/boot
.bootstrap/build/linux/runtime/Release/fpas-bootstrap --std-root src/fpas/std benchmarks/bootstrap/chunks.fpas .temp-data/boot/chunks-c
bin/fpas build --release benchmarks/bootstrap/chunks.fpasproj .temp-data/boot/chunks-release
.temp-data/boot/chunks-c .temp-data/boot/chunks-c.csv
.temp-data/boot/chunks-release .temp-data/boot/chunks-release.csv
```

## Runtime export

The [native bootstrap](../compiler/native-compiler.md#native-bootstrap) exports the runtime to C.
The [raw memory emitter](../../../../src/bootstrap/codegen/x64/memory.c) supports static text, stack storage, callbacks and native calls.
It cannot emit `RUNTIME_SERVICE` or `RUNTIME_IMAGE` directly.

Direct generation would need the runtime entry table, default bindings, execution cells, frames, fibers and environment access.
It would also need [callback stubs](../../../../src/bootstrap/codegen/x64/runtime.c) and [foreign calls](../../../../src/bootstrap/codegen/x64/raw_call.c).
Windows requires PE imports, shadow space and stack probes. Linux requires ELF relocations, libc imports and System V entry arguments.

See [C operations](../../../../src/bootstrap/runtime/source_ops.h), [binary embedding](../../../../cmake/embed-binary.cmake) and [MSVC runtime rules](../../../../cmake/native-msvc.cmake).

## Bootstrap measurements

The measurements compare revision `82a9e13e6` with the C compiler and native build changes below.
Both builds used the same FPAS sources, FPASM archive (SHA-256 prefix `773b975e4108b524`) and Release optimization.
The 24-processor host ran MSVC 19.52 with CMake 4.4.4 on Windows and GCC 15.2 with CMake 4.2.3 in WSL.
Windows built one MSBuild project at a time. WSL used 24 jobs on the Linux filesystem.

| First-party source | Windows files / lines | Linux files / lines |
| --- | ---: | ---: |
| Compiler input | 357 / 99,664 | 357 / 99,672 |
| Runtime input | 201 / 51,346 | 203 / 50,716 |
| Standard library input | 27 / 6,010 | 27 / 6,010 |

Counts include comments and blank lines. Bootstrap C and headers totalled 27,062 lines (+236) and CMake 1,883 (+7).
Tests added 299 FPAS lines. The benchmark and clock used 181 lines.

### Full bootstrap times

Each system alternated three clean builds per version. Times are medians in seconds with the range in parentheses.
The total covers startup through SDK publication. Each step has its own median from build messages.
C compilation includes linking, packaging and compilation of the exported runtime. Export measures the separate C source generation.
The overlap row covers concurrent CUI and C builds on Linux. Other work includes tool startup and target changes.

| Step | Windows base | Windows current | Linux base | Linux current |
| --- | ---: | ---: | ---: | ---: |
| Complete bootstrap | 558.1 (504.8–1,001.9) | 197.7 (124.1–267.8) | 254.1 (246.3–347.2) | 200.3 (190.1–251.5) |
| CMake configuration | 7.7 (7.5–10.8) | 6.7 (6.2–10.8) | 55.5 (52.9–119.6) | 57.1 (51.6–101.4) |
| CUI | 8.7 (8.1–8.7) | 6.8 (5.7–8.3) | 37.0 (36.6–52.9) | 38.2 (35.8–38.6) |
| C compilation, linking and packaging | 28.4 (25.2–36.6) | 13.5 (12.8–22.4) | 11.6 (11.0–14.8) | 10.8 (9.7–11.0) |
| Runtime export to C | 0.38 (0.36–0.73) | 0.37 (0.35–0.78) | 0.14 (0.13–0.18) | 0.13 (0.13–0.14) |
| Generated runtime compilation | 11.4 (11.4–13.7) | 3.5 (3.4–4.9) | 7.8 (7.8–10.1) | 7.5 (6.8–7.7) |
| Overlap with CUI | 0 | 0 | 11.7 (11.1–15.0) | 11.0 (9.8–11.1) |
| Other work before Stage 1 | 3.92 (3.72–6.63) | 3.58 (3.36–6.66) | 0.38 (0.37–0.61) | 0.36 (0.33–0.71) |
| Stage 1 generation | 0.43 (0.41–0.83) | 0.43 (0.40–0.62) | 0.25 (0.24–0.26) | 0.25 (0.25–0.27) |
| Runtime archive | 374.46 (348.81–555.56) | 6.85 (6.66–14.27) | 55.52 (52.69–57.06) | 6.08 (6.07–6.87) |
| Release compiler | 77.20 (60.93–135.99) | 44.69 (39.17–91.97) | 52.05 (49.75–52.87) | 43.39 (42.20–48.26) |
| Host check and library setup | 3.18 (2.34–4.59) | 2.83 (2.40–4.79) | 0.46 (0.44–0.48) | 0.43 (0.42–0.46) |
| Standard library | 49.5 (43.2–235.4) | 96.7 (43.2–107.0) | 55.0 (48.9–61.0) | 54.0 (50.8–54.1) |
| Guides and SDK publication | 4.5 (3.6–6.6) | 5.0 (3.9–10.6) | 1.2 (1.1–2.5) | 1.3 (1.3–1.3) |

Load affected these times. Windows started at 2–45% processor use and reached 63% during one standard library build.
That step took 43.2–235.4 s with identical sources.
The one-minute Linux load average at startup was 0.16–1.06. CUI backend selection through X11 detection took 45.4–103.8 s.

The fastest builds exceeded the 120 s target at 124.1 s on Windows and 190.1 s on Linux.
Configuration, CUI and the standard library alone took 138.3 s in that Linux run.

The Release compiler build took the most time in Stage 1.
A Windows probe counted 18,155,427 array replacements that copied 9,260,481,093 bytes.
To investigate, group copies by caller and distinguish retained snapshots from temporary reads.

### Archive diagnostics

Separate runs counted both copies in [Aggregates.Replace](../../../../src/fpas/runtime/native/runtime/aggregates.fpas) before each `source_copy` call.
The counts exclude allocator and CPU cache costs.
Memory figures include `FPAS_PROFILE_OUTPUT` overhead. They cover the Stage 1 archive build unless the row names `JoinChunks`.
The clean builds used neither counters nor profiling.

The two largest Windows joins each replaced one element for every byte of their result.
The result lengths were 1,008,359 and 1,008,367 bytes.
These two buffers accounted for 2,033,591,879,570 copied bytes, or 99.88% of the baseline total.
For the 947,954-byte Linux archive, the same formula gives 1,797,218,405,032 bytes.

| Metric | Windows base | Windows current | Linux base | Linux current |
| --- | ---: | ---: | ---: | ---: |
| Array replacements | 7,173,540 | 3,207,160 | 6,613,046 | 2,879,374 |
| Array bytes copied | 2,036,087,390,679 | 920,646,671 | 1,799,545,206,882 | 850,235,301 |
| Calls to `JoinChunks` | 2,149 | 2,149 | 2,077 | 2,077 |
| Allocations in `JoinChunks` | 2,047,721 | 158 | 1,922,966 | 140 |
| Bytes allocated in `JoinChunks` | 2,033,928,679,453 | 9,166,140 | 1,797,528,442,641 | 6,133,591 |
| Heap allocations | 34,973,311 | 31,006,931 | 32,763,219 | 29,029,547 |
| Heap bytes allocated | 2,040,287,020,805 | 4,802,966,397 | 1,803,487,445,242 | 4,493,779,901 |
| Peak live heap bytes | 173,499,781 | 174,105,121 | 165,432,630 | 166,030,805 |
| Peak resident bytes | 248,131,584 | 234,897,408 | 413,515,776 | 331,505,664 |

Logical copies fell by more than 99.95% on both platforms. Peak live heap rose by about 0.6 MB.
Direct reads removed 154,136,478 calls to `fpn_get` from the Linux archive build.
Windows runtime frame entries fell from 62,270,620 to 42,459,293, excluding word routines without frames.

### Chunk benchmark results

The table gives median milliseconds per join over seven trials.
Base and current use the C bootstrap compiler. Release uses the published compiler.
Many means 32, 64, 128, 256 or 511 chunks as payload size increases.

Returning one chunk takes constant time. Across all sizes, Windows medians were 28–50 ns, 25–26 ns and 9–11 ns respectively.
Linux medians were 27–48 ns, 23–49 ns and 16–17 ns.

| System | Bytes | Two, base | Two, current | Two, Release | Many, base | Many, current | Many, Release |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Windows | 8,192 | 25.126 | 0.316 | 0.046 | 28.715 | 0.322 | 0.035 |
| Windows | 16,384 | 17.232 | 0.611 | 0.069 | 14.927 | 0.610 | 0.075 |
| Windows | 32,768 | 42.729 | 1.249 | 0.134 | 53.593 | 1.248 | 0.145 |
| Windows | 65,536 | 281.954 | 2.450 | 0.281 | 276.696 | 2.480 | 0.344 |
| Windows | 131,072 | 1,793.821 | 4.850 | 0.628 | 973.980 | 5.005 | 0.650 |
| Linux | 8,192 | 1.799 | 0.322 | 0.061 | 1.807 | 0.318 | 0.064 |
| Linux | 16,384 | 20.919 | 0.626 | 0.123 | 11.054 | 0.673 | 0.130 |
| Linux | 32,768 | 27.117 | 1.350 | 0.278 | 33.309 | 1.316 | 0.247 |
| Linux | 65,536 | 287.518 | 2.545 | 0.488 | 141.216 | 2.118 | 0.423 |
| Linux | 131,072 | 633.332 | 4.195 | 0.894 | 669.973 | 3.590 | 0.817 |

On Windows, a sixteenfold increase in payload size raised the current two-chunk time by a factor of 15.3.
The corresponding factor on Linux was 13.0.
The base timings fluctuate, especially at small sizes.
Use the copy counts to identify quadratic growth.

### Cost by change

Each row adds one change. Times are individual Windows builds in seconds at different loads.
Use the [repeated runs](#full-bootstrap-times) for end-to-end comparisons.
C tools include linking and packaging. Copy volume and peak memory come from separate archive probes.

| Cumulative variant | Added C lines | C tools | Archive | Compiler | Total | Copy volume (GB) | Peak resident (MiB) |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Base | 0 | 24.5 | 262.2 | 63.2 | 419.9 | 2,036.087 | 236.6 |
| Private array writes | 135 | 26.6 | 15.4 | 60.3 | 177.6 | 1.719 | 234.7 |
| Length queries and direct reads | 201 | 22.6 | 8.5 | 47.1 | 148.2 | 0.921 | 224.3 |
| Word routines and parallel C compilation | 231 | 18.1 | 8.8 | 44.7 | 137.2 | 0.921 | 224.0 |
| Scalar C registers | 236 | 13.1 | 7.2 | 39.8 | 129.9 | 0.921 | 224.0 |

### Reading an element before a write

An experimental check accepted a scalar element read with a single index load and no incoming branches.
The check added 13 lines of C.
In an 8,192-byte test with two passes, it reduced allocated bytes from 135,568,282 to 39,672.
In the Windows archive build, it avoided 26,762 copies totaling 270,453 bytes.
In the Release compiler build, it avoided 106,749 copies totaling 12,855,137 bytes.
These reductions cover 0.03% and 0.14% of array copy volume in the two builds.
The bootstrap keeps the narrower test.

### Record updates

A separate probe applied the same ownership test to record fields.
It allowed an immediate field read through a temporary with one use.
Only 36 of 2,166 field stores passed this test.
During the Windows archive build they accounted for 36,056 of 4,651,410 field replacements.
Their payloads totaled 2,516,000 of 392,603,936 bytes.
The Release compiler build used these sites for 109,876 of 24,186,458 replacements.
Their payloads totaled 6,724,544 of 1,802,541,000 bytes.
Even perfect reuse at these sites would save less than 1% of the field copies.
The bootstrap keeps the general record path.
