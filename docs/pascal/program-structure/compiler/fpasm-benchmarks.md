# FPASM benchmarks

The measurements below use x86-64 Windows and Linux in WSL on one AMD Ryzen AI 9 HX PRO 370.
Treat the numbers as observations on this host. Compare implementations within one operating system.
Each timing uses 15 samples. The tables give the median and median absolute deviation (MAD).
The runner alternates the order of the two executables. It checks every result and profiles allocations in a separate run.

## Reproduce the comparisons

Build the [benchmark runner](../cli/benchmarks.md) and the [search project](../../../../benchmarks/fpasm/search.fpasproj) from the repository root.
Use the same compiler and `--release` for the three byte searches.
Use two SDKs with the same target for the paired tests.
Set `BASE` and `CANDIDATE` to the paths of their compilers.
The base SDK for these measurements uses revision `7200b9fbf`.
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
.temp-data/bench --only lines --iterations 15 --baseline "$BASE" --compiler "$CANDIDATE"
.temp-data/bench --only images --quick --iterations 15 --baseline "$BASE" --compiler "$CANDIDATE"
bin/fpas build --release benchmarks/fpasm/browse.fpas .temp-data/browse
.temp-data/browse "$BASE" "$CANDIDATE"
```

On Windows, add `.exe` to the output paths and executable names.
See the [correctness tests](fpasm-tests.md) for the cases that the timing loops omit.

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
It rotates the order of the three calls and discards three warmup batches.
Early means the first byte matches. Late means only the last byte matches.
Each early batch runs 262144 searches. Each other batch covers at most 4 MiB.

Each cell gives nanoseconds per search ± MAD. Parentheses give decimal MB/s for full scans.

| System | Bytes | Case | FPAS | Scalar FPASM | SSE2 FPASM |
| --- | ---: | --- | ---: | ---: | ---: |
| Windows | 8 | early | 4.393 ± 0.009 | 3.970 ± 0.014 | 4.383 ± 0.012 |
| Windows | 8 | late | 8.451 ± 0.039 (946) | 5.605 ± 0.082 (1427) | 7.194 ± 0.011 (1111) |
| Windows | 8 | miss | 8.952 ± 0.083 (893) | 6.528 ± 0.083 (1225) | 7.383 ± 0.050 (1083) |
| Windows | 17 | early | 5.021 ± 0.016 | 4.035 ± 0.010 | 4.477 ± 0.022 |
| Windows | 17 | late | 15.011 ± 0.049 (1132) | 8.851 ± 0.886 (1920) | 4.480 ± 0.017 (3794) |
| Windows | 17 | miss | 14.738 ± 0.074 (1153) | 10.014 ± 0.417 (1697) | 4.811 ± 0.034 (3533) |
| Windows | 256 | early | 5.076 ± 0.028 | 4.095 ± 0.016 | 4.542 ± 0.035 |
| Windows | 256 | late | 169.488 ± 0.573 (1510) | 85.388 ± 7.666 (2998) | 10.852 ± 0.262 (23590) |
| Windows | 256 | miss | 167.468 ± 0.256 (1528) | 94.427 ± 0.579 (2711) | 13.098 ± 0.292 (19544) |
| Windows | 1048576 | early | 4.779 ± 0.022 | 4.048 ± 0.006 | 4.502 ± 0.012 |
| Windows | 1048576 | late | 643900.000 ± 1725.000 (1628) | 322525.000 ± 1650.000 (3251) | 27125.000 ± 325.000 (38657) |
| Windows | 1048576 | miss | 640475.000 ± 950.000 (1637) | 371400.000 ± 51125.000 (2823) | 34850.000 ± 5500.000 (30088) |
| Linux | 8 | early | 4.799 ± 0.425 | 4.598 ± 0.575 | 4.381 ± 0.261 |
| Linux | 8 | late | 8.566 ± 0.444 (933) | 6.991 ± 0.302 (1144) | 6.617 ± 0.422 (1208) |
| Linux | 8 | miss | 8.679 ± 0.342 (921) | 7.867 ± 0.387 (1016) | 7.363 ± 0.192 (1086) |
| Linux | 17 | early | 4.732 ± 0.082 | 3.998 ± 0.055 | 4.541 ± 0.079 |
| Linux | 17 | late | 11.521 ± 0.210 (1475) | 11.046 ± 0.232 (1538) | 4.393 ± 0.085 (3869) |
| Linux | 17 | miss | 12.368 ± 0.167 (1374) | 11.366 ± 0.098 (1495) | 4.591 ± 0.115 (3702) |
| Linux | 256 | early | 4.840 ± 0.118 | 3.965 ± 0.105 | 4.424 ± 0.085 |
| Linux | 256 | late | 125.178 ± 4.552 (2045) | 119.863 ± 1.934 (2135) | 9.665 ± 0.325 (26486) |
| Linux | 256 | miss | 125.769 ± 2.350 (2035) | 126.918 ± 1.752 (2017) | 10.582 ± 0.125 (24191) |
| Linux | 1048576 | early | 4.899 ± 0.317 | 4.153 ± 0.334 | 4.551 ± 0.203 |
| Linux | 1048576 | late | 428531.750 ± 11188.750 (2446) | 435745.250 ± 3296.250 (2406) | 27126.250 ± 1292.500 (38655) |
| Linux | 1048576 | miss | 430405.250 ± 1953.500 (2436) | 434310.250 ± 2812.750 (2414) | 27043.750 ± 3206.250 (38773) |

The SSE2 loop uses `MOVDQU`, `PCMPEQB` and `PMOVMSKB`. The loop then finds the first matching bit with `BSF`.
The scalar implementation reads one byte at a time.
The 8-byte case uses only the tail of the SSE2 implementation. Scalar code can be faster on short inputs and early hits.
The 17-byte and longer full scans show a clear gain from packed comparisons.
The SDK uses one checked loop for full groups and one scalar tail. It needs no separate size dispatcher.

## Line input and compiler commands

For the line tests, use the same release compiler with each version of the stream reader.
For the CLI tests, use the two complete SDKs.
The [line workload](../../../../benchmarks/std/io/lines.fpas) reads 8 MiB from preloaded 64 KiB blocks.
Each line occupies 32 or 4096 bytes including CRLF.
The [CLI workload](../../../../benchmarks/fpasm/browse.fpas) prepares 16 MiB of CRLF lines and one final line.
It times a missing one-byte search and a request for line 4097, including process startup and I/O.
It checks the complete output. It skips two warmup pairs.

| System | Case | Original ms ± MAD | With delimiter scan ms ± MAD | Faster pairs |
| --- | --- | ---: | ---: | ---: |
| Windows | `lines-short` | 251.904 ± 0.674 | 250.963 ± 0.949 | 11/15 |
| Windows | `lines-long` | 26.649 ± 1.171 | 21.106 ± 0.691 | 15/15 |
| Windows | `search` | 78.013 ± 0.654 | 22.764 ± 0.412 | 15/15 |
| Windows | `read` | 55.173 ± 0.698 | 33.356 ± 0.388 | 15/15 |
| Linux | `lines-short` | 242.541 ± 1.803 | 242.684 ± 1.920 | 8/15 |
| Linux | `lines-long` | 12.307 ± 0.174 | 6.865 ± 0.218 | 15/15 |
| Linux | `search` | 70.950 ± 0.495 | 18.751 ± 0.606 | 15/15 |
| Linux | `read` | 63.579 ± 3.535 | 37.195 ± 1.738 | 15/15 |

The [delimiter scan](../../std/bytes/scan.md) helps long lines and both CLI commands.
The short-line change is small. Managed allocation counts and bytes were identical in both line workloads.

## PNG scanlines

The [image benchmark](../../../../benchmarks/std/graphics/images.fpas) uses the same release compiler with two versions of row reconstruction.
Each quick run decodes a 64 by 64 RGBA image 16 times. The `png-decode` case uses the Sub filter.
The comparisons time the full decoder, including decompression and conversion to RGBA.

| System | Case | Original ms ± MAD | With FPASM ms ± MAD | Faster pairs |
| --- | --- | ---: | ---: | ---: |
| Windows | `png-decode` | 156.020 ± 0.770 | 144.762 ± 0.901 | 15/15 |
| Windows | `png-none` | 154.728 ± 0.918 | 145.556 ± 1.822 | 15/15 |
| Windows | `png-up` | 159.078 ± 2.548 | 148.770 ± 2.729 | 14/15 |
| Windows | `png-average` | 160.264 ± 1.449 | 146.475 ± 0.938 | 15/15 |
| Windows | `png-paeth` | 164.061 ± 1.567 | 145.990 ± 0.991 | 15/15 |
| Linux | `png-decode` | 152.431 ± 1.624 | 146.899 ± 1.567 | 15/15 |
| Linux | `png-none` | 150.318 ± 1.154 | 145.410 ± 1.709 | 14/15 |
| Linux | `png-up` | 152.946 ± 1.326 | 145.108 ± 0.851 | 14/15 |
| Linux | `png-average` | 155.469 ± 1.041 | 145.879 ± 1.386 | 15/15 |
| Linux | `png-paeth` | 159.890 ± 0.836 | 146.800 ± 0.901 | 15/15 |

The [decoder](../../std/graphics/png.md) processes None and Up in 16-byte groups.
Sub, Average and Paeth depend on bytes from the same row and keep their serial order.
Each run uses the same number of allocations. Row padding adds 256 bytes across 16 decodes.
The portable implementation remains available for [differential tests](fpasm-tests.md#compare-sdk-routines).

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
