# FPASM benchmarks

The measurements below use x86-64 Windows and Linux in WSL on one AMD Ryzen AI 9 HX PRO 370.
Treat the numbers as observations on this host. Compare implementations within one operating system.
Each runtime comparison uses 15 samples per implementation.
The tables give the median and median absolute deviation (MAD).
Paired measurements alternate the order of the executables. The runner checks each result and profiles allocations separately.
See [bounds checks and loop placement](fpasm-ranges.md) for the comparison with the CPU variants as the baseline.

See [atomic benchmarks](atomic-benchmarks.md) for shared counters, scheduler notifications, I/O workers and audio admission.

## Reproduce the comparisons

Build the [benchmark runner](../cli/benchmarks.md) and the [search project](../../../../benchmarks/fpasm/search.fpasproj) from the repository root.
Use the same compiler and `--release` for the five byte searches.
Use two SDKs with the same target for the paired tests.
Set `BASE` and `CANDIDATE` to the compiler paths. Use revision `7200b9fbf` for the word intrinsic baseline.
For the search, PNG and CLI comparisons, use the [CPU variant baseline](#cpu-variants-and-equal-delimiters).
For each comparison, keep the same benchmark sources for both compilers.

```sh
bin/fpas build --release benchmarks/fpasm/search.fpasproj .temp-data/search
.temp-data/search --check
.temp-data/search --measure
bin/fpas build --release benchmarks/runner/benchmarks.fpasproj .temp-data/bench
.temp-data/bench --only fpasm --quick
.temp-data/bench --only casts --iterations 15
bin/fpas build --release benchmarks/fpasm/casts.fpasproj .temp-data/casts
.temp-data/casts --measure
.temp-data/bench --only math --iterations 15 --baseline "$BASE" --compiler "$CANDIDATE"
.temp-data/bench --only fpasm --only lines --warmup 2 --iterations 15 --baseline "$BASE" --compiler "$CANDIDATE"
.temp-data/bench --only images --quick --warmup 2 --iterations 15 --baseline "$BASE" --compiler "$CANDIDATE"
bin/fpas build --release benchmarks/fpasm/browse.fpas .temp-data/browse
.temp-data/browse "$BASE" "$CANDIDATE"
```

On Windows, add `.exe` to the output paths and executable names.
See the [correctness tests](fpasm-tests.md) for the cases that the timing loops omit.

## CPU variants and equal delimiters

Use release SDKs for the same target. Set `OLD` and `NEW` to the SDK directories that contain `fpas` and `std/`.
The baseline for this comparison is `35ea8d500`. Build both executables from the same benchmark sources.
On Windows use `.exe` for every compiler and executable path.

The [delimiter driver](../../../../benchmarks/fpasm/delimiters.fpas) checks each expected index against a portable loop.
It covers early and late matches, misses, unaligned starts and lengths around a vector boundary.
It times one comparison path for equal bytes and another for different bytes.
For each 8 KiB late hit and unaligned miss the driver also measures 16384 calls.
See [span and search measurements](fpasm-ranges.md#sdk-callers) for the comparison with 1024 calls.
The [row driver](../../../../benchmarks/fpasm/rows.fpas) isolates PNG None and Up from decompression and pixel conversion.
The [preparation program](../../../../benchmarks/fpasm/prepare.fpas) copies each SDK's internal filters into a new directory with local unit names.
Start in the repository root with `.temp-data` present. Use fresh subdirectories for the two copies.

```sh
"$OLD/fpas" build --release benchmarks/fpasm/delimiters.fpas .temp-data/old-search
"$NEW/fpas" build --release benchmarks/fpasm/delimiters.fpas .temp-data/new-search
.temp-data/new-search .temp-data/old-search sse2 .temp-data/new-search auto
.temp-data/new-search .temp-data/old-search sse2 .temp-data/new-search sse2
.temp-data/new-search .temp-data/new-search sse2 .temp-data/new-search auto
.temp-data/new-search .temp-data/new-search portable .temp-data/new-search auto
"$NEW/fpas" run benchmarks/fpasm/prepare.fpas -- "$OLD/std" .temp-data/old-png
"$NEW/fpas" run benchmarks/fpasm/prepare.fpas -- "$NEW/std" .temp-data/new-png
"$OLD/fpas" build --release .temp-data/old-png/rows.fpas .temp-data/old-rows
"$NEW/fpas" build --release .temp-data/new-png/rows.fpas .temp-data/new-rows
.temp-data/new-rows .temp-data/old-rows sse2 .temp-data/new-rows auto
.temp-data/new-rows .temp-data/new-rows sse2 .temp-data/new-rows auto
.temp-data/new-rows .temp-data/new-rows portable .temp-data/new-rows auto
"$OLD/fpas" profile self --release --output .temp-data/old-profile.json benchmarks/fpasm/search.fpasproj
"$NEW/fpas" profile self --release --output .temp-data/new-profile.json benchmarks/fpasm/search.fpasproj
```

The [paired timer](../../../../benchmarks/fpasm/pairs.fpas) alternates two child processes and discards two warmup pairs.
The children time only the search or reconstruction loop. Each child checks the result before and after timing.
Use `portable` for the reference loop, `auto` to clear `FPAS_SIMD`, or `scalar` or `sse2` to select the baseline body.
The CSV reports median and MAD in nanoseconds per batch. Divide both by `count` for times per call.
`wins` counts pairs in which the second executable finished its timed loop first.

### Delimiter search

One search byte means that both arguments have the same value. A late match occurs at the last byte.
The previous SDK uses two SSE2 comparisons for each full group in both cases.
The current SDK checks equality once and uses one comparison per group for equal bytes.
Automatic selection uses AVX2 on this host. Each group fits entirely inside the array.

| System | Bytes sought | Input | Previous ns ± MAD | Current ns ± MAD | Wins |
| --- | ---: | --- | ---: | ---: | ---: |
| Windows | 1 | 8 miss | 12.08 ± 0.05 | 8.29 ± 0.02 | 15/15 |
| Windows | 1 | 31 miss | 16.59 ± 0.19 | 11.92 ± 0.05 | 15/15 |
| Windows | 1 | 8192 early | 5.74 ± 0.02 | 5.50 ± 0.01 | 15/15 |
| Windows | 1 | 8192 late | 252.73 ± 9.96 | 121.78 ± 1.46 | 15/15 |
| Windows | 1 | 8193 from 1 miss | 243.95 ± 0.98 | 119.92 ± 4.49 | 15/15 |
| Windows | 1 | 1048576 miss | 29525.00 ± 487.50 | 15025.00 ± 1162.50 | 15/15 |
| Windows | 2 | 8 miss | 12.07 ± 0.06 | 8.25 ± 0.04 | 15/15 |
| Windows | 2 | 31 miss | 16.72 ± 0.27 | 11.53 ± 0.07 | 15/15 |
| Windows | 2 | 8192 late | 253.61 ± 1.07 | 125.10 ± 3.32 | 15/15 |
| Windows | 2 | 8193 from 1 miss | 244.53 ± 0.59 | 119.34 ± 2.44 | 15/15 |
| Windows | 2 | 1048576 miss | 29287.50 ± 450.00 | 13975.00 ± 337.50 | 15/15 |
| Linux | 1 | 8 miss | 12.84 ± 0.34 | 8.01 ± 0.18 | 15/15 |
| Linux | 1 | 31 miss | 17.85 ± 0.35 | 11.31 ± 0.42 | 15/15 |
| Linux | 1 | 8192 early | 5.68 ± 0.10 | 6.07 ± 0.05 | 3/15 |
| Linux | 1 | 8192 late | 240.92 ± 2.50 | 133.83 ± 2.14 | 15/15 |
| Linux | 1 | 8193 from 1 miss | 258.00 ± 14.84 | 127.22 ± 2.00 | 15/15 |
| Linux | 1 | 1048576 miss | 31215.25 ± 1944.88 | 14702.88 ± 672.50 | 15/15 |
| Linux | 2 | 8 miss | 12.56 ± 0.26 | 8.04 ± 0.14 | 15/15 |
| Linux | 2 | 31 miss | 17.80 ± 0.26 | 11.92 ± 0.22 | 15/15 |
| Linux | 2 | 8192 late | 246.38 ± 6.18 | 149.90 ± 3.66 | 15/15 |
| Linux | 2 | 8193 from 1 miss | 258.72 ± 14.63 | 127.42 ± 1.06 | 14/15 |
| Linux | 2 | 1048576 miss | 29395.75 ± 246.75 | 14612.63 ± 527.13 | 15/15 |

For a late match in 8192 bytes, equal search bytes gave a speedup of 2.08× on Windows and 1.80× on Linux.
Two different bytes gave 2.03× and 1.64×. For a first-byte match on Linux the median increased by 0.39 ns.

### Separate the instruction width from the single-byte path

Compare the two SDKs with SSE2 forced on both to exclude the effect of 32-byte groups.
For the other comparisons use only the current SDK. The portable FPAS loop loads each byte once.
The 8-byte case is a miss. The 8192-byte case matches at the last byte.

| System | Comparison | Bytes sought | Input | A ns ± MAD | B ns ± MAD | B wins |
| --- | --- | ---: | --- | ---: | ---: | ---: |
| Windows | Old to new SSE2 | 1 | 8 miss | 12.04 ± 0.04 | 7.47 ± 0.05 | 15/15 |
| Windows | Old to new SSE2 | 1 | 8192 late | 252.83 ± 5.27 | 226.27 ± 2.25 | 14/15 |
| Windows | Old to new SSE2 | 2 | 8192 late | 253.71 ± 1.46 | 227.05 ± 3.03 | 15/15 |
| Windows | SSE2 to auto | 1 | 8192 late | 224.80 ± 3.03 | 121.48 ± 1.56 | 15/15 |
| Windows | SSE2 to auto | 2 | 8192 late | 223.44 ± 1.66 | 123.14 ± 1.07 | 15/15 |
| Windows | FPAS to auto | 1 | 8192 late | 8345.41 ± 6.64 | 121.39 ± 1.07 | 15/15 |
| Windows | FPAS to auto | 2 | 8192 late | 8358.50 ± 41.02 | 123.63 ± 0.78 | 15/15 |
| Linux | Old to new SSE2 | 1 | 8 miss | 12.64 ± 0.20 | 8.35 ± 0.33 | 14/15 |
| Linux | Old to new SSE2 | 1 | 8192 late | 251.25 ± 12.27 | 232.18 ± 1.48 | 15/15 |
| Linux | Old to new SSE2 | 2 | 8192 late | 258.40 ± 20.21 | 242.17 ± 6.52 | 14/15 |
| Linux | SSE2 to auto | 1 | 8192 late | 232.02 ± 2.63 | 132.30 ± 1.46 | 15/15 |
| Linux | SSE2 to auto | 2 | 8192 late | 241.76 ± 5.60 | 147.46 ± 1.65 | 15/15 |
| Linux | FPAS to auto | 1 | 8192 late | 6741.28 ± 91.70 | 134.77 ± 2.17 | 15/15 |
| Linux | FPAS to auto | 2 | 8192 late | 6200.84 ± 125.12 | 147.93 ± 2.37 | 15/15 |

With SSE2 on both sides, an 8-byte miss with one search byte took 38% less time on Windows and 34% less on Linux.
The late 8192-byte match also improved on both systems. These results include changes to register allocation and loop layout.
The comparison within the current SDK isolates the effect of selecting the wider body.

### Build and memory costs

The [runner](../cli/benchmarks.md) times one uncached release build of the search project per compiler.
The separate `profile self` run measures compiler memory. The `fpasm-single` profile measures program memory.
Heap means peak live managed storage. RSS means peak resident memory. Executable size includes the other four searches.
Do not infer a build speedup from one compilation.

| System | SDK | Build ms | Compiler heap MiB | Compiler RSS MiB | Program heap KiB | Program RSS MiB | Executable bytes |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Windows | Previous | 553.4 | 94.08 | 134.79 | 44.8 | 6.69 | 661012 |
| Windows | Current | 561.0 | 94.14 | 134.81 | 44.8 | 6.68 | 663060 |
| Linux | Previous | 682.0 | 97.48 | 146.53 | 44.8 | 3.70 | 655812 |
| Linux | Current | 719.0 | 97.53 | 146.68 | 44.8 | 3.70 | 655812 |

The compiler needed about 54 KiB more peak heap storage on each system. Each search program allocated 45967 managed bytes in the `fpasm-single` run.
The peak live heap stayed at 44.8 KiB. The Windows executable grew by 2048 bytes. The Linux executable kept the same size.

## Compile a block of word operations

The [source generator](../../../../benchmarks/fpasm/dense.fpas) writes a program with 300 rotations and 300 byte reversals in one block.
Use the compiler profiler to measure allocation separately from execution time.

```sh
bin/fpas run benchmarks/fpasm/dense.fpas > .temp-data/dense.fpas
bin/fpas --cache-max-mb 0 build --release .temp-data/dense.fpas .temp-data/dense
.temp-data/dense
bin/fpas profile self --release --output .temp-data/dense-profile.json .temp-data/dense.fpas
```

The program must print `66020188574944424`.
The Windows comparison used three development builds of the compiler.
For each build, set `FPAS_PROFILE_OUTPUT` to a separate file and run the uncached `build --release` command above.
Read `allocatedBytes` and `peakHeapBytes` from each profile. Unset the variable before timing the program.
An optimized SDK compiler can report different allocation counts.
The first compiler counted all uses in an integer array and replaced operations one at a time.
The second used one byte per value to mark uses outside the final branch.
The third also built each changed operation array once during constant propagation and operand replacement.

| Compiler | Total allocated bytes | Peak live heap bytes |
| --- | ---: | ---: |
| Count each use | 600401924 | 23050109 |
| Mark other uses | 565963477 | 23049323 |
| Mark other uses and build each array once | 487865341 | 23049323 |

The two changes reduced total allocation by 18.7%. The peak live heap size stayed near 23 MB.
The last two compilers emitted identical executables.

## Word intrinsics

The [math workload](../../../../benchmarks/std/math/math.fpas) calls bit counts, rotation, byte reversal and wrapping addition.
For the first comparison, give each compiler its own runtime and a copy of the base SDK's standard library sources.
Use the [portable bit operations](../../../../src/fpas/std/math/bits.fpas) in both copies.
Omit the standard library archive. This isolates the release intrinsics from changes to the portable code.
The release compiler with [intrinsics](native-backend.md#scalar-ssa) won all 15 pairs on each system.
The checksum was `4325591`. Each profiled run made 304 managed allocations for 27897 bytes.
Build time comes from one compilation per executable. The peak resident size measures the running program.

| System | Code | Run ms ± MAD | Build ms | Peak MiB | Executable bytes |
| --- | --- | ---: | ---: | ---: | ---: |
| Windows | Portable | 15.629 ± 0.548 | 734.056 | 6.63 | 619540 |
| Windows | Intrinsic | 9.089 ± 0.545 | 755.103 | 6.61 | 607764 |
| Linux | Portable | 8.394 ± 0.235 | 768.030 | 3.08 | 614660 |
| Linux | Intrinsic | 1.358 ± 0.039 | 709.402 | 3.08 | 602372 |

Profile a separate uncached build of the math project with each compiler.
Set `FPAS_PROFILE_OUTPUT` for the build only. The table gives the compiler's managed heap use.

| System | Code | Allocated bytes | Peak live bytes | Live bytes at exit |
| --- | --- | ---: | ---: | ---: |
| Windows | Portable | 172615166 | 20938539 | 0 |
| Windows | Intrinsic | 171267850 | 21171132 | 0 |
| Linux | Portable | 155945227 | 20848276 | 0 |
| Linux | Intrinsic | 154606658 | 21079282 | 0 |

The compiler allocated about 1.34 MB less in each build. Its peak live heap increased by about 0.23 MB.
The following comparison uses the complete SDKs with their own libraries and archives.
It includes the changes to the portable routines. Both timing tables include process startup.

| System | Base SDK ms ± MAD | Current SDK ms ± MAD | Faster pairs |
| --- | ---: | ---: | ---: |
| Windows | 10.215 ± 0.200 | 8.840 ± 0.238 | 15/15 |
| Linux | 3.013 ± 0.047 | 1.306 ± 0.054 | 15/15 |

The encodings include `ROL`, `ROR` and `BSWAP`.
`BSF` and `BSR` use conditional moves to define the result for zero.
The bit count uses shifts, masks and multiplication. It does not require the optional `POPCNT` instruction.

## First matching byte

The [driver](../../../../benchmarks/fpasm/search.fpas) calls [portable FPAS](../../../../benchmarks/fpasm/bytescan/portable.fpas), [scalar FPASM](../../../../benchmarks/fpasm/bytescan/scalar.fpasm) and [SSE2 FPASM](../../../../benchmarks/fpasm/bytescan/x64.fpasm) directly.
The [checks](../../../../benchmarks/fpasm/bytescan/checks.fpas) compare exact indices. The [timer](../../../../benchmarks/fpasm/bytescan/measure.fpas) prepares each input before timing.
It rotates the order of five calls and discards three warmup batches.
The three direct searches below provide reference values.
The `fpasm-single` and `fpasm-pair` cases call [UntilEither](../../std/bytes/scan.md) with one and two distinct bytes.
On a miss the timer converts the array length to -1 once per batch. All five quick checksums are `1048448`.
Early means the first byte matches. Late means only the last byte matches.
Each early batch runs 262144 searches. Each other batch covers at most 4 MiB.

Each cell gives nanoseconds per search ± MAD in the same release executable.
The first three columns search for one byte. SDK single and SDK pair use automatic CPU selection.

| System | Bytes | Case | FPAS | Scalar FPASM | SSE2 | SDK single | SDK pair |
| --- | ---: | --- | ---: | ---: | ---: | ---: | ---: |
| Windows | 8 | early | 4.01 ± 0.02 | 3.64 ± 0.01 | 3.79 ± 0.03 | 5.04 ± 0.00 | 5.02 ± 0.01 |
| Windows | 8 | late | 7.56 ± 0.10 | 5.74 ± 0.04 | 6.03 ± 0.08 | 8.25 ± 0.05 | 7.70 ± 0.07 |
| Windows | 8 | miss | 7.45 ± 0.03 | 6.65 ± 0.52 | 6.75 ± 0.35 | 8.55 ± 0.10 | 7.85 ± 0.07 |
| Windows | 17 | early | 4.48 ± 0.01 | 3.60 ± 0.01 | 3.92 ± 0.01 | 5.39 ± 0.03 | 5.40 ± 0.03 |
| Windows | 17 | late | 11.19 ± 0.14 | 10.15 ± 0.05 | 4.25 ± 0.02 | 5.57 ± 0.04 | 5.73 ± 0.03 |
| Windows | 17 | miss | 11.30 ± 0.23 | 10.93 ± 0.23 | 4.63 ± 0.01 | 5.71 ± 0.06 | 5.95 ± 0.03 |
| Windows | 256 | early | 4.50 ± 0.01 | 3.62 ± 0.01 | 3.95 ± 0.02 | 5.28 ± 0.04 | 5.34 ± 0.02 |
| Windows | 256 | late | 118.55 ± 7.58 | 125.96 ± 0.32 | 9.31 ± 0.04 | 7.90 ± 0.02 | 8.51 ± 0.02 |
| Windows | 256 | miss | 125.16 ± 0.66 | 126.67 ± 0.68 | 9.52 ± 0.09 | 8.42 ± 0.02 | 9.24 ± 0.01 |
| Windows | 1048576 | early | 4.48 ± 0.01 | 3.60 ± 0.01 | 3.93 ± 0.01 | 5.23 ± 0.01 | 5.30 ± 0.01 |
| Windows | 1048576 | late | 419975.00 ± 3050.00 | 424450.00 ± 1250.00 | 26600.00 ± 125.00 | 10650.00 ± 250.00 | 13650.00 ± 75.00 |
| Windows | 1048576 | miss | 421250.00 ± 875.00 | 421325.00 ± 400.00 | 26450.00 ± 25.00 | 10400.00 ± 75.00 | 13550.00 ± 25.00 |
| Linux | 8 | early | 4.10 ± 0.06 | 3.65 ± 0.03 | 3.77 ± 0.05 | 5.33 ± 0.04 | 5.37 ± 0.04 |
| Linux | 8 | late | 7.35 ± 0.06 | 4.84 ± 0.05 | 5.13 ± 0.06 | 9.44 ± 0.03 | 8.09 ± 0.05 |
| Linux | 8 | miss | 7.51 ± 0.05 | 5.11 ± 0.02 | 5.27 ± 0.03 | 9.76 ± 0.08 | 8.21 ± 0.14 |
| Linux | 17 | early | 4.05 ± 0.05 | 3.64 ± 0.03 | 3.83 ± 0.04 | 5.98 ± 0.03 | 6.07 ± 0.03 |
| Linux | 17 | late | 11.13 ± 0.08 | 6.84 ± 0.02 | 3.89 ± 0.04 | 5.94 ± 0.02 | 6.04 ± 0.02 |
| Linux | 17 | miss | 11.29 ± 0.10 | 7.08 ± 0.09 | 4.08 ± 0.05 | 5.95 ± 0.03 | 6.09 ± 0.05 |
| Linux | 256 | early | 4.05 ± 0.04 | 3.65 ± 0.05 | 3.85 ± 0.03 | 5.85 ± 0.03 | 5.87 ± 0.02 |
| Linux | 256 | late | 122.82 ± 0.69 | 77.44 ± 0.76 | 9.45 ± 0.18 | 9.14 ± 0.04 | 9.37 ± 0.05 |
| Linux | 256 | miss | 122.45 ± 0.37 | 79.31 ± 0.64 | 9.87 ± 0.22 | 10.29 ± 0.02 | 10.61 ± 0.02 |
| Linux | 1048576 | early | 4.07 ± 0.04 | 3.64 ± 0.02 | 3.83 ± 0.02 | 5.90 ± 0.03 | 5.93 ± 0.05 |
| Linux | 1048576 | late | 425591.25 ± 3679.25 | 246462.00 ± 3005.75 | 26961.00 ± 340.75 | 13959.00 ± 65.25 | 14254.50 ± 173.00 |
| Linux | 1048576 | miss | 427918.00 ± 2672.50 | 245247.00 ± 3970.00 | 26578.00 ± 20.25 | 13846.25 ± 32.50 | 14187.00 ± 135.50 |

The SSE2 loop uses `MOVDQU`, `PCMPEQB` and `PMOVMSKB`. The loop then finds the first matching bit with `BSF`.
The AVX2 loop uses `VMOVDQU`, `VPCMPEQB` and `VPMOVMSKB`.
The two-byte path also uses `VPOR`. It combines lane results before it extracts the mask.
For an early match, the setup cost can exceed the cost of a scalar search.
For a 1 MiB miss, the single-byte SDK call took 10.40 µs on Windows and 13.85 µs on Linux.
The independent SSE2 loop took about 27 µs on each system.

### Measure complete processes

The runner includes process startup. Each case searches an 8193-byte array 4096 times without a match.
Then it repeats the search 4096 times with a match at the last byte.
All five cases must print the same checksum. The last two cases call `UntilEither` in both SDKs. The full checksum is `33550336`.

| System | Case | Previous ms ± MAD | Current ms ± MAD | Wins |
| --- | --- | ---: | ---: | ---: |
| Windows | `fpasm-portable` | 49.517 ± 0.363 | 35.805 ± 0.528 | 15/15 |
| Windows | `fpasm-scalar` | 24.953 ± 0.421 | 37.493 ± 0.728 | 0/15 |
| Windows | `fpasm-sse2` | 11.104 ± 0.372 | 11.141 ± 0.656 | 5/15 |
| Windows | `fpasm-single` | 11.572 ± 0.376 | 9.448 ± 0.215 | 15/15 |
| Windows | `fpasm-pair` | 12.074 ± 0.840 | 10.228 ± 0.675 | 13/15 |
| Linux | `fpasm-portable` | 39.012 ± 0.450 | 29.358 ± 0.220 | 15/15 |
| Linux | `fpasm-scalar` | 17.634 ± 0.309 | 18.069 ± 0.229 | 4/15 |
| Linux | `fpasm-sse2` | 3.176 ± 0.239 | 3.048 ± 0.164 | 9/15 |
| Linux | `fpasm-single` | 3.639 ± 0.182 | 2.258 ± 0.055 | 15/15 |
| Linux | `fpasm-pair` | 3.375 ± 0.110 | 2.435 ± 0.143 | 15/15 |

The single-byte and two-byte SDK searches took 18.4% and 15.3% less time on Windows. The reductions on Linux were 38.0% and 27.9%.
The Windows scalar FPASM control took 50.3% longer. Two other runs showed increases of 45.6% and 48.5%.
The two builds placed identical loop instructions at different addresses. An isolated build produced identical executables and a change below 1%.
The [placement test](fpasm-ranges.md#scalar-loop-placement) reproduces the effect within one executable and checks the shorter loop.

## Line input and compiler commands

Use the two complete SDKs from the [CPU variant comparison](#cpu-variants-and-equal-delimiters).
The [line workload](../../../../benchmarks/std/io/lines.fpas) reads 8 MiB from preloaded 64 KiB blocks.
Each line occupies 32 or 4096 bytes including CRLF.
The separate `lines-fragmented` case reads a file in 1 KiB blocks.
It counts 1 MiB before LF, including CR in the last byte of a block.
With `--quick`, it counts 64 KiB before LF.
The [CLI workload](../../../../benchmarks/fpasm/browse.fpas) prepares 16 MiB of CRLF lines and one final line.
It times a missing one-byte search and a request for line 4097, including process startup and I/O.
It checks the complete output. It skips two warmup pairs.

| System | Case | Previous ms ± MAD | Current ms ± MAD | Wins |
| --- | --- | ---: | ---: | ---: |
| Windows | `lines-short` | 248.582 ± 1.209 | 248.421 ± 1.216 | 8/15 |
| Windows | `lines-long` | 17.570 ± 0.595 | 17.426 ± 0.523 | 10/15 |
| Windows | `fpas search` | 20.943 ± 0.292 | 21.138 ± 0.346 | 8/15 |
| Windows | `fpas read` | 32.926 ± 0.435 | 32.252 ± 0.334 | 14/15 |
| Linux | `lines-short` | 234.113 ± 1.292 | 233.887 ± 0.890 | 10/15 |
| Linux | `lines-long` | 6.669 ± 0.250 | 6.569 ± 0.101 | 8/15 |
| Linux | `fpas search` | 18.901 ± 0.284 | 19.095 ± 1.160 | 9/15 |
| Linux | `fpas read` | 34.934 ± 0.613 | 35.240 ± 0.761 | 8/15 |

For line input, the median fell by at most 1.5% on either system. The CLI results varied by command and system.
Each process also does work outside the search loop.

## PNG scanlines

The [row comparison](#cpu-variants-and-equal-delimiters) measures one reconstruction.
Rows shorter than 256 bytes use the local 16-byte loop. For 256 bytes or more, the selected routine processes a multiple of 32 bytes.
The remaining bytes use 16-byte groups and a scalar tail.

| System | Filter | Bytes | Previous ns ± MAD | Current ns ± MAD | Wins |
| --- | --- | ---: | ---: | ---: | ---: |
| Windows | none | 31 | 77.93 ± 0.58 | 72.45 ± 0.30 | 15/15 |
| Windows | none | 255 | 107.84 ± 1.90 | 84.00 ± 1.53 | 15/15 |
| Windows | none | 256 | 91.89 ± 0.59 | 77.99 ± 0.55 | 15/15 |
| Windows | none | 8192 | 522.27 ± 3.91 | 246.48 ± 14.45 | 15/15 |
| Windows | none | 65535 | 3462.50 ± 12.50 | 1137.50 ± 3.13 | 15/15 |
| Windows | up | 31 | 84.04 ± 0.84 | 78.84 ± 0.24 | 15/15 |
| Windows | up | 255 | 116.90 ± 1.80 | 91.43 ± 0.30 | 15/15 |
| Windows | up | 256 | 99.02 ± 0.67 | 80.09 ± 0.34 | 15/15 |
| Windows | up | 8192 | 628.52 ± 5.86 | 272.27 ± 3.13 | 15/15 |
| Windows | up | 65535 | 4331.25 ± 28.13 | 1543.75 ± 6.25 | 15/15 |
| Linux | none | 31 | 86.46 ± 0.66 | 77.31 ± 0.34 | 15/15 |
| Linux | none | 255 | 100.32 ± 1.58 | 88.81 ± 0.80 | 15/15 |
| Linux | none | 256 | 81.67 ± 1.29 | 72.59 ± 1.72 | 15/15 |
| Linux | none | 8192 | 602.03 ± 5.39 | 225.54 ± 3.99 | 15/15 |
| Linux | none | 65535 | 4400.47 ± 27.28 | 1205.09 ± 16.31 | 15/15 |
| Linux | up | 31 | 93.67 ± 0.65 | 81.32 ± 0.41 | 15/15 |
| Linux | up | 255 | 112.32 ± 2.14 | 93.95 ± 1.06 | 15/15 |
| Linux | up | 256 | 87.20 ± 0.85 | 73.34 ± 0.45 | 15/15 |
| Linux | up | 8192 | 778.27 ± 6.77 | 271.18 ± 2.66 | 15/15 |
| Linux | up | 65535 | 5889.28 ± 51.03 | 1663.44 ± 7.50 | 15/15 |

For 8192-byte rows, compare the current SSE2 and portable implementations with automatic selection.

| System | Comparison | Filter | A ns ± MAD | B ns ± MAD | B wins |
| --- | --- | --- | ---: | ---: | ---: |
| Windows | SSE2 to auto | none | 337.11 ± 3.91 | 217.58 ± 6.25 | 15/15 |
| Windows | SSE2 to auto | up | 442.97 ± 2.34 | 269.92 ± 3.91 | 15/15 |
| Windows | FPAS to auto | none | 153926.95 ± 530.86 | 221.09 ± 6.64 | 15/15 |
| Windows | FPAS to auto | up | 229639.45 ± 1189.84 | 271.09 ± 2.34 | 15/15 |
| Linux | SSE2 to auto | none | 345.42 ± 2.70 | 227.27 ± 4.42 | 15/15 |
| Linux | SSE2 to auto | up | 455.51 ± 2.74 | 270.12 ± 1.68 | 15/15 |
| Linux | FPAS to auto | none | 155283.06 ± 1264.81 | 219.48 ± 7.36 | 15/15 |
| Linux | FPAS to auto | up | 232163.03 ± 921.97 | 277.87 ± 6.85 | 15/15 |

At 8192 bytes the new SDK reconstructed None and Up rows 2.12× to 2.87× as fast as the previous SDK.
The same-SDK comparison shows a smaller gain from 32-byte groups alone.
The new SSE2 loop also separates the two filters before processing groups.

The [image benchmark](../../../../benchmarks/std/graphics/images.fpas) measures all five filters in the two complete SDKs.
Each quick run decodes a 64 by 64 RGBA image 16 times. The `png-decode` case uses the Sub filter.
The comparisons time the full decoder, including decompression and conversion to RGBA.

| System | Case | Previous ms ± MAD | Current ms ± MAD | Wins |
| --- | --- | ---: | ---: | ---: |
| Windows | `png-decode` | 141.230 ± 0.501 | 140.674 ± 0.630 | 13/15 |
| Windows | `png-none` | 142.167 ± 0.961 | 140.565 ± 0.672 | 11/15 |
| Windows | `png-up` | 143.730 ± 1.434 | 144.930 ± 1.832 | 5/15 |
| Windows | `png-average` | 144.065 ± 0.766 | 144.113 ± 1.792 | 9/15 |
| Windows | `png-paeth` | 143.957 ± 0.460 | 142.822 ± 0.693 | 11/15 |
| Linux | `png-decode` | 137.220 ± 0.902 | 136.611 ± 0.978 | 9/15 |
| Linux | `png-none` | 136.558 ± 0.371 | 136.430 ± 0.543 | 8/15 |
| Linux | `png-up` | 135.871 ± 1.140 | 136.031 ± 0.754 | 9/15 |
| Linux | `png-average` | 137.180 ± 0.841 | 136.381 ± 0.672 | 12/15 |
| Linux | `png-paeth` | 138.911 ± 0.721 | 137.293 ± 0.568 | 11/15 |

The full-image medians changed by less than 1.2% on either system.
The faster row loop does not give a comparable speedup for these small images.
Sub, Average and Paeth depend on bytes from the same row and keep their serial order.
The [differential tests](fpasm-tests.md#compare-sdk-routines) compare the [decoder](../../std/graphics/png.md) with the portable implementation.

## Numeric conversions

The [numeric workload](../../../../benchmarks/fpasm/casts.fpas) calls two loops in the same release executable.
One uses FPAS `cast`. The [FPASM loop](../../../../benchmarks/fpasm/casts/kernel.fpasm) uses
`f64.cast_i32`, `f32.cast_f64` and `f64.cast_f32`.
Both loops scale each signed integer by 1/8, round to `float32` and accumulate in `float64`.
The first two inputs of each group round in opposite directions at a tie.

The `casts-wide` pair converts `uint64` to `float64` and back.
Every second input has bit 63 set. The inputs are multiples of 2048, so each conversion is exact.
Both loops extract a 13-bit field, convert it to `uint16` and back to `uint64`, then add the field and the high bit.

Each run processes 8192 elements 512 times. The expected checksums are `393216` and `17179869184`.
With `--quick` there are 16 passes and the expected checksums are `12288` and `536870912`.
The [timer](../../../../benchmarks/fpasm/timing.fpas) alternates the order of the FPAS and FPASM loops in one process.
It discards two warmup pairs. The timed section includes the loads, arithmetic and checksum check.
Input generation and process startup are outside this section.
The [full conversion matrix](fpasm-tests.md#check-the-source) checks every numeric type pair.

| System | Loop | FPAS ms ± MAD | FPASM ms ± MAD | Faster FPASM pairs |
| --- | --- | ---: | ---: | ---: |
| Windows | `casts` | 16.578 ± 0.044 | 16.227 ± 0.097 | 15/15 |
| Windows | `casts-wide` | 7.391 ± 0.028 | 8.002 ± 0.021 | 0/15 |
| Linux | `casts` | 16.585 ± 0.041 | 16.413 ± 0.030 | 15/15 |
| Linux | `casts-wide` | 7.487 ± 0.046 | 8.100 ± 0.040 | 0/15 |

The signed sample loop took 1–2% less time with FPASM.
The wide loop took about 8% more time on both systems. Keep that loop in FPAS.
Both languages use the [same conversion encoder](../../../../src/fpas/compiler/compiler/backend/x64/machine/conversions.fpas).
The timings compare complete loops. They cannot isolate the cost of one conversion.

## PCM conversion and clipping

Build the [offline mixer](../../std/audio/benchmark.md#measure-integer-input-and-saturation) in release mode.
Run it with `--pcm`. Use the same compiler for all three builds.

- **Inline FPAS** uses the original integer decode loop and limits each stereo frame in the renderer.
- **Portable** calls the [portable decoder](../../../../src/fpas/std/audio/wav/portable.fpas) and
  [limiter](../../../../src/fpas/std/audio/mixer/portable.fpas) through the same interfaces as the kernels.
  To select these units on x86-64, use a copy of the standard library with the portable imports in both callers.
- **FPASM** uses the [integer PCM kernel](../../../../src/fpas/std/audio/wav/x64.fpasm) and
  [limiter](../../../../src/fpas/std/audio/mixer/x64.fpasm) on x86-64.

Rotate the order of the three executables. Discard three rounds and measure 15 more.
Each process reports the median of 301 samples after 16 warmup calls.
The table shows the median and MAD of these process medians in microseconds.
The last column counts rounds in which FPASM took less time than inline FPAS.
All three builds gave checksums of -18.5, -17.5 and 2.

| System | Work per call | Inline FPAS | Portable | FPASM | Wins |
| --- | --- | ---: | ---: | ---: | ---: |
| Windows | Decode 4096 samples | 114.80 ± 2.10 | 162.90 ± 3.90 | 86.90 ± 2.60 | 15/15 |
| Windows | Render 256 frames, no clipping | 32.40 ± 0.20 | 38.80 ± 0.50 | 26.30 ± 0.50 | 15/15 |
| Windows | Render 256 frames, 256 clipped samples | 31.20 ± 0.10 | 37.00 ± 0.50 | 25.70 ± 0.30 | 15/15 |
| Linux | Decode 4096 samples | 92.75 ± 0.43 | 135.91 ± 1.18 | 65.27 ± 0.39 | 15/15 |
| Linux | Render 256 frames, no clipping | 30.88 ± 0.09 | 36.71 ± 0.11 | 24.78 ± 0.05 | 15/15 |
| Linux | Render 256 frames, 256 clipped samples | 29.14 ± 0.13 | 34.69 ± 0.15 | 23.80 ± 0.16 | 15/15 |

The decoder uses [checked numeric conversions](fpasm.md#checked-numeric-conversions) for signed integer input.
The limiter checks the magnitude before rounding to `float32`.
These loops use scalar instructions. The [automatic vectorizer](native-vector-loops.md#automatic-loop-vectorization)
still handles accumulation for eligible stereo voices.
