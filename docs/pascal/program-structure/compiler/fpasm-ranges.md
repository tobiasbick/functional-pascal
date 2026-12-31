# FPASM bounds checks and loop placement

Use the [checked span rules](fpasm.md#bounds-checks) to decide which accesses need a check.
This page measures three effects separately.

1. Change the address of a scalar loop without changing its instruction bytes.
2. Compare equal byte updates with the span length or a separate count as the bound.
3. Compare two compilers on the same loops and SDK callers.

The baseline is revision `f4c591dd9` with CPU variants and the single-byte path for equal delimiters.
The tests use release builds on x86-64 Windows and Linux in WSL on the [same host](fpasm-benchmarks.md).
Automatic selection uses AVX2 on this host. Compare results within one operating system.
The tables show median time ± median absolute deviation (MAD). A win means the second time in a pair is lower.
A difference smaller than the variation does not establish a speedup.

Run the commands from the repository root. Set `BASE` and `CANDIDATE` to the absolute paths of the two compilers.
Use a new directory below `.temp-data`. On Windows, add `.exe` to the executable names.

## Scalar loop placement

The [generator](../../../../benchmarks/fpasm/layout.fpas) makes 128 copies of the [scalar search](../../../../benchmarks/fpasm/bytescan/scalar.fpasm).
It changes the size of instructions for an empty array. Timed calls use nonempty arrays.
The [driver](../../../../benchmarks/fpasm/placement.fpas) reads its own PE or ELF image.
It locates each loop from the unsigned comparison through the backward jump.
It requires identical bytes for all 128 loops in one executable. The two builds can use different instructions.

```sh
D=.temp-data/placement
"$CANDIDATE" run benchmarks/fpasm/layout.fpas -- "$D"
"$BASE" build --release "$D/placement.fpas" "$D/base"
"$CANDIDATE" build --release "$D/placement.fpas" "$D/current"
"$D/current" --check
"$D/base" > "$D/base.csv"
"$D/current" > "$D/current.csv"
```

The check runs all copies on empty inputs, hits and misses. It requires the optimized loop to fit in 32 bytes and one 64-byte region.
For timing, keep each process on one logical CPU. Each sample searches 8193 bytes 512 times.
One input has no hit. The other has a hit at index 8192. The driver rotates the first slot by seven each round.
It discards three rounds and measures 15. Each row gives the start offset modulo 64 and the time in nanoseconds.
The table groups the 256 row medians for each build. It gives the median and MAD across rows in microseconds per batch.

| System | Loop bytes | Start modulo 64 | Rows | µs per batch |
| --- | ---: | --- | ---: | ---: |
| Windows | 47 | 0 to 17 | 72 | 1003.70 ± 19.60 |
| Windows | 47 | 18 to 31 | 56 | 1744.25 ± 39.95 |
| Windows | 47 | 32 to 63 | 128 | 1015.05 ± 23.45 |
| Windows | 32 | All measured offsets (0 to 28) | 256 | 868.50 ± 5.30 |
| Linux | 47 | 0 to 17 | 72 | 986.23 ± 4.86 |
| Linux | 47 | 18 to 31 | 56 | 1711.41 ± 2.71 |
| Linux | 47 | 32 to 63 | 128 | 987.39 ± 1.98 |
| Linux | 32 | All measured offsets (0 to 26) | 256 | 870.54 ± 4.85 |

In the Windows executable for all five searches the 47-byte scalar loop starts at offset 4 with `35ea8d500` and at offset 20 with `f4c591dd9`.
The instruction bytes match. These offsets are in the two distinct timing groups.
Offsets 32 to 63 also cross a 64-byte boundary, but their times are close to those of offsets 0 to 17.
A boundary crossing by itself does not explain the slowdown. The data show sensitivity to placement on this host.
They do not identify a particular CPU mechanism or predict the cost on other processors.

The [indexed encoder](native-backend.md#machine-code-stage) uses the base and index registers directly and loads the byte into its destination.
The increment writes the loop parameter in place when the only edge move returns that result to the same parameter.
Together these changes remove five register moves and a zero displacement.
The 32-byte loop fits at any offset from 0 to 32. The compiler adds padding before the label if necessary.
The backward jump skips that padding.
In the current Windows executable the loop starts at offset 20 again. It ends inside the same 64-byte region.

The [portable search](../../../../benchmarks/fpasm/bytescan/portable.fpas) uses a counted loop over an integer array.
The entry checks that the array has at least one byte. The loop exits at the last valid index.
The compiler can use this proof for the indexed load. It keeps the checked counter increment.

Vector loops can place the test after the load and advance. The entry jumps to the test before the first load.
The branch for the next group jumps directly to the load. The exit and its register moves stay outside the loop.
For a mask that reaches a branch parameter, the allocator checks the values that the comparison and both exits still need.
A register used on a separate path can then hold the mask without a stack store and reload.

The scalar search process on Windows took 37.3% less time than `f4c591dd9`.
It won all 15 pairs. A second run with the compiler order reversed gave 23.93 ± 1.10 ms for the current compiler and 39.36 ± 0.57 ms for the baseline (15 wins).
Against `35ea8d500` the same comparison gave 23.44 ± 0.39 vs 26.01 ± 0.73 ms (15 wins).
The [original 50.3% increase](fpasm-benchmarks.md#measure-complete-processes) did not recur.

## Span updates

The [byte update benchmark](../../../../benchmarks/fpasm/spans.fpas) calls [scalar and vector kernels](../../../../benchmarks/fpasm/spans/kernels.fpasm).
Each kernel adds one to every byte modulo 256.
The sizes are multiples of both vector widths. Each batch repeats the call `4194304 div size + 1` times.
Allocation, initialization and the check of every byte occur outside the timer.

```sh
D=.temp-data
"$BASE" build --release benchmarks/fpasm/spans.fpas "$D/base-spans"
"$CANDIDATE" build --release benchmarks/fpasm/spans.fpas "$D/spans"
"$D/spans" "$D/base-spans" auto "$D/spans" auto
"$D/spans" "$D/base-spans" sse2 "$D/spans" sse2
"$D/spans" --cost
FPAS_SIMD=sse2 "$D/spans" --cost
```

The [paired driver](../../../../benchmarks/fpasm/pairs.fpas) alternates executable order, skips two warmup pairs and keeps 15 pairs.
Use `--sample` for one run and `--portable` to check the FPAS reference.
For `--cost` the [timer](../../../../benchmarks/fpasm/timing.fpas) alternates two routines in the same process with the same warmup and sample counts.

- **Argument** uses a separate count equal to the array length at run time. The compiler must check the load.
  The store to the same index can use the completed load as proof.
- **Length** uses `span.len`. The branch proves the load and store. Neither operation needs an additional check.

The routines also differ in how they receive the bound and where the linker places them.
The comparison measures the complete loops. It cannot isolate the cost of one instruction.

### Cost of the remaining check

The times below are microseconds per batch with the current compiler. The timer labels Argument as baseline and Length as current.

| System | Kernel | Bytes | Argument | Length | Wins |
| --- | --- | --- | ---: | ---: | ---: |
| Windows | Scalar | 256 | 2392.40 ± 8.70 | 2195.40 ± 3.40 | 15/15 |
| Windows | Scalar | 8192 | 1182.90 ± 2.80 | 1026.30 ± 1.80 | 15/15 |
| Windows | Scalar | 1048576 | 1717.10 ± 133.30 | 1386.60 ± 9.60 | 14/15 |
| Windows | AVX2 | 256 | 953.50 ± 2.90 | 895.60 ± 1.70 | 15/15 |
| Windows | AVX2 | 8192 | 67.90 ± 1.40 | 60.20 ± 0.30 | 14/15 |
| Windows | AVX2 | 1048576 | 174.50 ± 3.20 | 177.00 ± 8.60 | 9/15 |
| Windows | SSE2 | 256 | 958.90 ± 3.60 | 902.90 ± 2.40 | 15/15 |
| Windows | SSE2 | 8192 | 100.50 ± 0.90 | 88.90 ± 0.50 | 14/15 |
| Windows | SSE2 | 1048576 | 212.30 ± 3.20 | 204.80 ± 4.50 | 13/15 |
| Linux | Scalar | 256 | 2696.62 ± 8.47 | 2128.41 ± 25.70 | 15/15 |
| Linux | Scalar | 8192 | 1752.28 ± 6.28 | 1032.27 ± 5.47 | 15/15 |
| Linux | Scalar | 1048576 | 2236.18 ± 38.23 | 1297.21 ± 11.55 | 15/15 |
| Linux | AVX2 | 256 | 990.34 ± 20.74 | 938.91 ± 16.02 | 11/15 |
| Linux | AVX2 | 8192 | 71.12 ± 1.25 | 59.80 ± 0.78 | 14/15 |
| Linux | AVX2 | 1048576 | 86.75 ± 15.41 | 74.15 ± 10.10 | 9/15 |
| Linux | SSE2 | 256 | 1898.79 ± 23.38 | 952.44 ± 17.55 | 15/15 |
| Linux | SSE2 | 8192 | 144.65 ± 25.49 | 86.68 ± 0.60 | 15/15 |
| Linux | SSE2 | 1048576 | 110.30 ± 5.36 | 105.00 ± 3.97 | 9/15 |

At 8192 bytes the scalar loop with a length bound took 13% less time on Windows and 41% less on Linux.
The AVX2 loop saved 7.7 µs on Windows and 11.3 µs on Linux. At 1 MiB the vector results vary more between runs.

### Compiler comparison

The two SDKs compile the same update source. The table gives microseconds per batch for 8192 bytes.

| System | Kernel | Bound | Baseline | Current | Wins |
| --- | --- | --- | ---: | ---: | ---: |
| Windows | Scalar | length | 2089.10 ± 19.30 | 1027.70 ± 4.80 | 15/15 |
| Windows | Scalar | argument | 3034.90 ± 234.80 | 1193.50 ± 2.60 | 15/15 |
| Windows | AVX2 | length | 105.80 ± 2.90 | 61.70 ± 0.20 | 15/15 |
| Windows | AVX2 | argument | 105.60 ± 2.30 | 76.70 ± 1.50 | 15/15 |
| Windows | SSE2 | length | 166.60 ± 3.00 | 94.90 ± 1.60 | 14/15 |
| Windows | SSE2 | argument | 162.60 ± 1.20 | 101.30 ± 1.10 | 15/15 |
| Linux | Scalar | length | 3540.47 ± 42.66 | 1063.13 ± 19.19 | 15/15 |
| Linux | Scalar | argument | 2656.90 ± 40.72 | 1787.38 ± 15.38 | 15/15 |
| Linux | AVX2 | length | 100.02 ± 0.95 | 63.20 ± 0.88 | 15/15 |
| Linux | AVX2 | argument | 100.56 ± 3.37 | 75.31 ± 3.71 | 14/15 |
| Linux | SSE2 | length | 160.82 ± 0.89 | 90.15 ± 0.51 | 15/15 |
| Linux | SSE2 | argument | 162.76 ± 3.42 | 120.89 ± 3.40 | 14/15 |

The independent count still needs a check. The compiler can remove the second check at the store.
At 8192 bytes the length-based scalar update took 51% less time on Windows and 70% less on Linux.
The AVX2 update took 42% and 37% less time, respectively.
The change includes direct indexed addressing and fewer register moves.

### Portable update

Run `"$D/spans" "$D/spans" portable "$D/spans" auto` with the current compiler's executable.
Both sides update the whole array. The reference uses an FPAS loop over a `var` parameter.
The result includes the cost of the different array update mechanisms. The times are microseconds per batch.

| System | Kernel | Bytes | FPAS | FPASM | Wins |
| --- | --- | --- | ---: | ---: | ---: |
| Windows | Scalar | 8192 | 117326.50 ± 1192.30 | 1035.00 ± 8.10 | 15/15 |
| Windows | AVX2 | 256 | 117708.80 ± 934.70 | 893.90 ± 6.80 | 15/15 |
| Windows | AVX2 | 8192 | 116588.00 ± 731.70 | 62.30 ± 0.60 | 15/15 |
| Windows | AVX2 | 1048576 | 144871.70 ± 661.20 | 179.10 ± 13.60 | 15/15 |
| Linux | Scalar | 8192 | 114357.44 ± 495.73 | 1054.89 ± 10.38 | 15/15 |
| Linux | AVX2 | 256 | 116210.40 ± 1084.79 | 935.36 ± 12.00 | 15/15 |
| Linux | AVX2 | 8192 | 115094.67 ± 1091.97 | 62.93 ± 0.82 | 15/15 |
| Linux | AVX2 | 1048576 | 142287.41 ± 850.50 | 455.73 ± 50.40 | 15/15 |

## SDK callers

Use the [delimiter and PNG commands](fpasm-benchmarks.md#cpu-variants-and-equal-delimiters).
Set `OLD` to the baseline SDK and `NEW` to the current SDK. Give both executables the same mode, either `auto` or `sse2`.
Use the same [driver sources](fpasm-benchmarks.md#reproduce-the-comparisons) for both builds.

### Delimiter search

The [delimiter driver](../../../../benchmarks/fpasm/delimiters.fpas) checks each index against a portable byte search.
One needle means that the two search bytes are equal.
The 8192-byte case has a hit at the last byte. The 8193-byte case starts at index 1 and has no hit.
Both examine 8192 bytes. The table gives nanoseconds per call for short and sustained batches.

| System | CPU path | Needles | Bytes | Match | Calls | Baseline | Current | Wins |
| --- | --- | --- | --- | --- | --- | ---: | ---: | ---: |
| Windows | AVX2 | 1 | 8192 | Late | 1024 | 122.95 ± 1.95 | 84.18 ± 0.59 | 15/15 |
| Windows | AVX2 | 1 | 1048576 | Miss | 8 | 15075.00 ± 1150.00 | 8750.00 ± 175.00 | 15/15 |
| Windows | AVX2 | 1 | 8192 | Late | 16384 | 133.84 ± 5.88 | 84.55 ± 1.06 | 15/15 |
| Windows | AVX2 | 2 | 8192 | Late | 1024 | 127.54 ± 4.10 | 94.04 ± 1.86 | 15/15 |
| Windows | AVX2 | 2 | 8193 | Miss | 1024 | 122.56 ± 4.10 | 89.75 ± 1.07 | 15/15 |
| Windows | AVX2 | 2 | 1048576 | Miss | 8 | 14100.00 ± 250.00 | 8787.50 ± 175.00 | 15/15 |
| Windows | AVX2 | 2 | 8192 | Late | 16384 | 140.47 ± 6.65 | 90.93 ± 1.01 | 15/15 |
| Windows | AVX2 | 2 | 8193 | Miss | 16384 | 131.06 ± 3.31 | 89.80 ± 1.75 | 15/15 |
| Windows | SSE2 | 1 | 8192 | Late | 1024 | 238.87 ± 4.69 | 139.36 ± 3.32 | 15/15 |
| Windows | SSE2 | 1 | 1048576 | Miss | 8 | 27737.50 ± 375.00 | 15537.50 ± 262.50 | 15/15 |
| Windows | SSE2 | 1 | 8192 | Late | 16384 | 236.13 ± 6.18 | 145.36 ± 2.45 | 15/15 |
| Windows | SSE2 | 2 | 8192 | Late | 1024 | 230.66 ± 3.61 | 184.08 ± 0.98 | 15/15 |
| Windows | SSE2 | 2 | 8193 | Miss | 1024 | 241.21 ± 3.81 | 181.54 ± 2.05 | 14/15 |
| Windows | SSE2 | 2 | 1048576 | Miss | 8 | 27650.00 ± 300.00 | 20787.50 ± 175.00 | 15/15 |
| Windows | SSE2 | 2 | 8192 | Late | 16384 | 253.06 ± 4.85 | 183.72 ± 1.33 | 15/15 |
| Windows | SSE2 | 2 | 8193 | Miss | 16384 | 239.56 ± 4.02 | 181.79 ± 2.59 | 15/15 |
| Linux | AVX2 | 1 | 8192 | Late | 1024 | 142.88 ± 10.34 | 85.48 ± 1.16 | 15/15 |
| Linux | AVX2 | 1 | 1048576 | Miss | 8 | 18217.00 ± 2519.75 | 9528.00 ± 321.75 | 15/15 |
| Linux | AVX2 | 1 | 8192 | Late | 16384 | 146.81 ± 12.75 | 85.83 ± 1.03 | 15/15 |
| Linux | AVX2 | 2 | 8192 | Late | 1024 | 149.15 ± 1.60 | 90.39 ± 1.64 | 15/15 |
| Linux | AVX2 | 2 | 8193 | Miss | 1024 | 140.84 ± 9.49 | 86.33 ± 0.78 | 15/15 |
| Linux | AVX2 | 2 | 1048576 | Miss | 8 | 16871.88 ± 1922.25 | 9263.88 ± 280.63 | 15/15 |
| Linux | AVX2 | 2 | 8192 | Late | 16384 | 151.86 ± 3.25 | 90.43 ± 1.61 | 15/15 |
| Linux | AVX2 | 2 | 8193 | Miss | 16384 | 131.84 ± 2.94 | 86.49 ± 3.90 | 15/15 |
| Linux | SSE2 | 1 | 8192 | Late | 1024 | 234.13 ± 1.52 | 143.89 ± 1.89 | 15/15 |
| Linux | SSE2 | 1 | 1048576 | Miss | 8 | 27778.88 ± 790.38 | 15352.75 ± 293.00 | 15/15 |
| Linux | SSE2 | 1 | 8192 | Late | 16384 | 231.60 ± 2.88 | 141.27 ± 4.00 | 15/15 |
| Linux | SSE2 | 2 | 8192 | Late | 1024 | 237.98 ± 4.82 | 180.91 ± 3.01 | 15/15 |
| Linux | SSE2 | 2 | 8193 | Miss | 1024 | 225.62 ± 0.94 | 180.90 ± 1.42 | 14/15 |
| Linux | SSE2 | 2 | 1048576 | Miss | 8 | 27648.63 ± 508.50 | 20558.88 ± 191.63 | 15/15 |
| Linux | SSE2 | 2 | 8192 | Late | 16384 | 231.88 ± 2.79 | 181.68 ± 0.96 | 15/15 |
| Linux | SSE2 | 2 | 8193 | Miss | 16384 | 226.62 ± 1.61 | 180.38 ± 2.61 | 15/15 |

For two different bytes the SSE2 kernel computes the last valid group start after checking that the array has at least 16 bytes.
The loop uses one unsigned comparison with that limit. The benchmark includes both short and sustained runs because their costs per call can differ.
At 8192 bytes both batch sizes took less time for one and two needles on both systems.
The 1 MiB AVX2 miss with two needles took 38% less time on Windows and 45% less on Linux.

### PNG scanlines

The [row driver](../../../../benchmarks/fpasm/rows.fpas) checks the result against the portable filter.
The group loop checks the whole interval at entry. The scalar tail and the checked copy retain their own checks.
The table gives nanoseconds per row for the None and Up filters.

| System | CPU path | Filter | Bytes | Baseline | Current | Wins |
| --- | --- | --- | --- | ---: | ---: | ---: |
| Windows | AVX2 | none | 8192 | 216.80 ± 8.20 | 165.63 ± 2.73 | 15/15 |
| Windows | AVX2 | none | 65535 | 1162.50 ± 12.50 | 887.50 ± 6.25 | 15/15 |
| Windows | AVX2 | up | 8192 | 264.84 ± 3.91 | 197.27 ± 3.52 | 14/15 |
| Windows | AVX2 | up | 65535 | 1584.38 ± 25.00 | 1012.50 ± 12.50 | 12/15 |
| Windows | SSE2 | none | 8192 | 335.55 ± 3.91 | 299.22 ± 5.47 | 15/15 |
| Windows | SSE2 | none | 65535 | 2106.25 ± 12.50 | 1809.38 ± 9.38 | 15/15 |
| Windows | SSE2 | up | 8192 | 444.92 ± 5.86 | 301.95 ± 8.20 | 15/15 |
| Windows | SSE2 | up | 65535 | 2968.75 ± 21.88 | 1515.63 ± 59.38 | 15/15 |
| Linux | AVX2 | none | 8192 | 222.25 ± 4.74 | 195.76 ± 3.72 | 14/15 |
| Linux | AVX2 | none | 65535 | 1228.91 ± 23.81 | 1098.34 ± 56.03 | 15/15 |
| Linux | AVX2 | up | 8192 | 274.04 ± 3.68 | 214.51 ± 11.59 | 15/15 |
| Linux | AVX2 | up | 65535 | 1686.00 ± 12.19 | 1345.03 ± 66.38 | 14/15 |
| Linux | SSE2 | none | 8192 | 359.63 ± 12.29 | 257.29 ± 10.84 | 14/15 |
| Linux | SSE2 | none | 65535 | 2274.94 ± 19.09 | 1651.25 ± 30.69 | 15/15 |
| Linux | SSE2 | up | 8192 | 460.79 ± 2.31 | 299.08 ± 6.54 | 14/15 |
| Linux | SSE2 | up | 65535 | 3179.44 ± 12.81 | 2098.97 ± 15.66 | 14/15 |

For a 65535-byte Up row the AVX2 time fell by 36% on Windows and 20% on Linux.
The row benchmark excludes decompression, parsing and file I/O.

### Searches in one process

Use `--measure` on [the search project](../../../../benchmarks/fpasm/search.fpasproj) with the current SDK.
The [driver](../../../../benchmarks/fpasm/bytescan/measure.fpas) rotates five implementations in one process.
It discards three rounds and keeps 15. Each batch contains `4194304 div size` searches.
The table gives nanoseconds per search for a late hit or miss. SDK single and SDK pair use AVX2.

| System | Bytes | Match | FPAS | Scalar FPASM | SSE2 FPASM | SDK single | SDK pair |
| --- | --- | --- | --- | --- | ---: | ---: | ---: |
| Windows | 256 | late | 76.34 ± 0.49 | 64.77 ± 0.25 | 7.45 ± 0.21 | 7.03 ± 0.03 | 7.39 ± 0.22 |
| Windows | 256 | miss | 99.10 ± 2.33 | 79.09 ± 0.27 | 8.24 ± 0.24 | 7.59 ± 0.28 | 7.22 ± 0.04 |
| Windows | 1048576 | late | 225550.00 ± 3450.00 | 214525.00 ± 800.00 | 20250.00 ± 100.00 | 8525.00 ± 75.00 | 8775.00 ± 50.00 |
| Windows | 1048576 | miss | 322400.00 ± 950.00 | 215100.00 ± 950.00 | 16050.00 ± 325.00 | 8650.00 ± 75.00 | 8850.00 ± 25.00 |
| Linux | 256 | late | 84.92 ± 5.50 | 82.45 ± 2.00 | 7.29 ± 0.01 | 7.34 ± 0.01 | 7.52 ± 0.01 |
| Linux | 256 | miss | 106.62 ± 4.65 | 77.69 ± 1.37 | 7.97 ± 0.08 | 7.01 ± 0.02 | 7.10 ± 0.01 |
| Linux | 1048576 | late | 236523.00 ± 9242.75 | 217785.00 ± 2780.50 | 15311.50 ± 398.25 | 9089.75 ± 125.25 | 8764.00 ± 105.00 |
| Linux | 1048576 | miss | 300759.50 ± 14166.75 | 216061.75 ± 2862.75 | 15810.00 ± 248.00 | 8989.75 ± 25.25 | 8734.00 ± 60.25 |

### Search processes

Run the [benchmark runner](fpasm-benchmarks.md#reproduce-the-comparisons) with `--only fpasm --only lines`, `--only images --quick` and `--only gzip` in separate runs.
Use `--warmup 2 --iterations 15` for each run. The times in milliseconds include process startup and all work in the executable.

| System | Search process | Baseline | Current | Wins |
| --- | --- | ---: | ---: | ---: |
| Windows | `fpasm-portable` | 38.138 ± 0.285 | 35.198 ± 2.656 | 12/15 |
| Windows | `fpasm-scalar` | 40.896 ± 1.128 | 25.640 ± 1.243 | 15/15 |
| Windows | `fpasm-sse2` | 12.755 ± 0.905 | 11.845 ± 0.301 | 13/15 |
| Windows | `fpasm-single` | 13.224 ± 0.826 | 12.614 ± 1.059 | 11/15 |
| Windows | `fpasm-pair` | 11.593 ± 0.280 | 11.169 ± 0.621 | 10/15 |
| Linux | `fpasm-portable` | 29.873 ± 0.252 | 22.337 ± 0.692 | 15/15 |
| Linux | `fpasm-scalar` | 18.259 ± 0.390 | 15.841 ± 0.124 | 15/15 |
| Linux | `fpasm-sse2` | 3.027 ± 0.119 | 2.297 ± 0.065 | 14/15 |
| Linux | `fpasm-single` | 2.421 ± 0.081 | 1.887 ± 0.072 | 15/15 |
| Linux | `fpasm-pair` | 2.295 ± 0.091 | 1.876 ± 0.054 | 15/15 |

The scalar FPASM search took less time in every pair on both systems.
The portable FPAS search took 25% less time on Linux. On Windows the result varied more.
On Windows, the variation in SDK search times is too large to establish a process speedup.

### Complete SDK workloads

The [CLI benchmark](../../../../benchmarks/fpasm/browse.fpas) times `search` and `read` on a 16 MiB file and verifies their output. The table gives milliseconds per process.

The [image benchmark](../../../../benchmarks/std/graphics/images.fpas) includes 16 decodes of one 64 by 64 PNG or 32 JPEG decodes. `png-decode` uses the Sub filter.
The [gzip benchmark](../../../../benchmarks/std/compress/gzip.fpas) runs 32 decodes of a dynamic Huffman block or 32 encodes with one verification.
The stream test uses four round trips of 17 chunks each.

| System | Operation | Baseline | Current | Wins |
| --- | --- | ---: | ---: | ---: |
| Windows | `lines-short` | 252.377 ± 1.199 | 251.071 ± 0.944 | 8/15 |
| Windows | `lines-long` | 18.390 ± 0.510 | 18.626 ± 0.856 | 9/15 |
| Windows | `png-decode` | 146.133 ± 2.877 | 128.581 ± 2.228 | 15/15 |
| Windows | `png-none` | 144.697 ± 1.528 | 126.473 ± 1.011 | 15/15 |
| Windows | `png-up` | 144.078 ± 1.377 | 126.353 ± 1.644 | 15/15 |
| Windows | `png-average` | 144.014 ± 0.940 | 126.425 ± 1.291 | 15/15 |
| Windows | `png-paeth` | 143.481 ± 0.794 | 125.763 ± 0.490 | 15/15 |
| Windows | `jpeg-decode` | 35.451 ± 0.445 | 35.614 ± 1.000 | 8/15 |
| Windows | `gzip-encode` | 68.796 ± 0.614 | 56.876 ± 0.573 | 15/15 |
| Windows | `gzip-decode` | 36.743 ± 0.880 | 29.488 ± 0.513 | 15/15 |
| Windows | `gzip-stream` | 206.621 ± 2.002 | 161.297 ± 0.509 | 15/15 |
| Windows | CLI search | 22.151 ± 0.434 | 21.984 ± 0.824 | 8/15 |
| Windows | CLI read | 32.322 ± 0.325 | 32.221 ± 0.197 | 9/15 |
| Linux | `lines-short` | 245.689 ± 2.722 | 243.188 ± 1.373 | 9/15 |
| Linux | `lines-long` | 7.139 ± 0.233 | 7.040 ± 0.158 | 8/15 |
| Linux | `png-decode` | 141.479 ± 1.023 | 122.923 ± 1.136 | 15/15 |
| Linux | `png-none` | 141.067 ± 2.483 | 121.158 ± 0.990 | 15/15 |
| Linux | `png-up` | 141.425 ± 0.912 | 121.776 ± 0.810 | 15/15 |
| Linux | `png-average` | 140.019 ± 0.589 | 121.977 ± 0.658 | 15/15 |
| Linux | `png-paeth` | 141.081 ± 1.096 | 122.242 ± 0.434 | 15/15 |
| Linux | `jpeg-decode` | 28.050 ± 0.124 | 28.045 ± 0.347 | 5/15 |
| Linux | `gzip-encode` | 50.471 ± 0.591 | 49.655 ± 0.896 | 7/15 |
| Linux | `gzip-decode` | 22.086 ± 0.300 | 21.391 ± 0.229 | 13/15 |
| Linux | `gzip-stream` | 161.578 ± 1.613 | 161.061 ± 0.978 | 7/15 |
| Linux | CLI search | 19.464 ± 0.669 | 20.211 ± 0.787 | 4/15 |
| Linux | CLI read | 35.987 ± 0.445 | 35.691 ± 0.655 | 9/15 |

Line input, CLI search and CLI read had no consistent change on either system.
For Linux CLI search the current compiler won 4 of 15 pairs. With reversed order it took 19.04 ± 0.21 ms and the baseline took 19.41 ± 0.41 ms.

The smaller row loops alone did not improve all complete PNG cases.
In a separate Linux run with the previous [DEFLATE decoder](../../std/compress/deflate.md), `png-decode` rose from 138.96 to 147.12 ms (0 wins).
The same regression appeared with the SDK order reversed.
A separate `profile run --sample` on the full workload placed 96% of the samples inside `Inflate.Decode` and its callees.
The sampling points favor calls. The percentages guided the investigation and do not give exact costs.

The decoder now looks up short literal and length codes and copies matches as soon as the distance is available.
All five complete PNG cases took 12% to 13% less time on Windows and 13% to 14% less on Linux.
With the SDK order reversed, the current PNG cases won 75 of 75 pairs on Windows and 74 of 75 on Linux.
The results include the compiler and decoder changes.
The gzip cases took 17% to 22% less time on Windows. The Linux decoder took 3% less time.
The other two Linux gzip workloads won 7 of 15 pairs each.

The [prefix table](../../std/compress/deflate.md#block-boundaries-and-memory) uses up to 1 KiB for 512 entries.
The separate process profiles show the same peak heap values on both systems.
The image benchmark executable grew by 4 KiB on both systems.
The gzip executable grew by 4.5 KiB on Windows and 4 KiB on Linux.

| Case | Baseline peak heap (bytes) | Current peak heap (bytes) | Baseline allocations | Current allocations |
| --- | ---: | ---: | ---: | ---: |
| `png-decode` | 2047776 | 2054168 | 1134 | 1185 |
| `gzip-decode` | 1773370 | 1813810 | 4966 | 5321 |
| `gzip-stream` | 4197484 | 4197652 | 2544 | 2570 |

The decoder builds a table for each dynamic literal alphabet. The fixed alphabet shares one table.
The heap and native memory counters returned to zero at exit in all three cases.

### Audio

Build the [mixer](../../std/audio/benchmark.md#measure-integer-input-and-saturation) with each SDK.
Alternate the executables with `--pcm`. Discard three pairs and keep 15.
The table gives microseconds per decode or render. Each sample is the median that the mixer reports.
The decoder checks the extra bytes of each multi-byte sample and the separate output index.
The mixer can use the loop guard for the output. The sum and gain arrays have independent bounds.

| System | Case | Baseline | Current | Wins |
| --- | --- | ---: | ---: | ---: |
| Windows | pcm16=4096 | 82.10 ± 0.50 | 80.80 ± 1.00 | 13/15 |
| Windows | clipped=0 | 25.30 ± 0.10 | 25.40 ± 0.40 | 7/15 |
| Windows | clipped=256 | 25.10 ± 0.10 | 25.00 ± 0.10 | 9/15 |
| Linux | pcm16=4096 | 64.00 ± 0.59 | 63.39 ± 0.78 | 11/15 |
| Linux | clipped=0 | 24.93 ± 0.17 | 25.06 ± 0.15 | 4/15 |
| Linux | clipped=256 | 23.86 ± 0.16 | 24.24 ± 0.20 | 3/15 |

The median PCM decode time fell by less than 2%. For 256 clipped samples the Linux render took 0.38 µs longer.

### Build and memory costs

Profile the compiler separately with `profile self --release` on `benchmarks/fpasm/search.fpasproj`.
Use the runner profile for the `fpasm-single` process. The table gives peak heap, native memory and resident set size (RSS).

| System | SDK | Compiler heap MiB | Compiler RSS MiB | Compiler native MiB | Run heap KiB | Run RSS MiB | Executable bytes |
| --- | --- | --- | --- | --- | ---: | ---: | ---: |
| Windows | Baseline | 94.16 | 135.00 | 118.77 | 44.8 | 6.69 | 663060 |
| Windows | Current | 94.16 | 134.79 | 118.80 | 44.8 | 6.70 | 663060 |
| Linux | Baseline | 97.55 | 146.54 | 123.28 | 44.8 | 3.83 | 655812 |
| Linux | Current | 97.56 | 146.70 | 123.32 | 44.8 | 3.83 | 655812 |

Measure release builds of the same search project without profiling. Alternate the SDKs for two warmup pairs and 15 timed pairs.
Disable the cache with `--cache-max-mb 0` and use a new `--cache-dir` per build.
For warm builds, reuse one private cache directory per SDK. Run each executable with `--check` outside the timer.

| System | Cache | Baseline ms | Current ms | Wins |
| --- | --- | ---: | ---: | ---: |
| Windows | Disabled | 596.52 ± 6.70 | 592.43 ± 3.91 | 10/15 |
| Windows | Warm | 104.12 ± 0.62 | 104.39 ± 0.91 | 6/15 |
| Linux | Disabled | 639.43 ± 21.43 | 617.36 ± 16.84 | 8/15 |
| Linux | Warm | 117.66 ± 2.68 | 123.41 ± 8.00 | 5/15 |

The measurements do not show a consistent change in build time.
A second Linux run with reversed SDK order gave 120.88 ± 5.47 ms for the current compiler and 119.34 ± 1.74 ms for the baseline with warm caches.
The baseline won 8 of those 15 pairs.

A separate warm build with `FPAS_PROFILE_OUTPUT` included the cost of retaining [cached unit bodies](../build/unit-format.md).
Peak compiler heap rose by 25 KiB on Windows and 6 KiB on Linux.
Peak native memory rose by 36 KiB and 38 KiB, respectively.
The runner reported the same search executable sizes and peak run heap for both SDKs.
The runner passes an absolute project path. With a relative path the current Windows executable was 512 bytes smaller.
The scalar loop had the same address and instruction bytes in both files.

## When to keep a check

Use checked spans. A loop over the span length can already avoid all repeated checks.
If the caller passes a separate count, the count can exceed the length at run time.
Clamping the count would suppress an error. Rejecting it at entry could suppress writes before the first invalid access.
Use the checked loop when the complete interval has no proof.
The SDK measurements show no need for [unchecked FPASM pointers](../../../future/runtime-gaps.md#unchecked-fpasm-pointers).
