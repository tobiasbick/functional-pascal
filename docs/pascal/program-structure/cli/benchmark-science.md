# Scientific computing benchmarks

The measurements used native x86-64 SDKs on Windows and Linux.
The checkout included the scientific library and benchmark changes on top of `9c8c0efd1`.
Linux ran in WSL on the Linux filesystem. Both systems used the same host.
All 14 full workloads returned matching checksums on both platforms in both modes.

## Method

Build each [workload](benchmarks.md#workloads) with `--release --cache-max-mb 0`.
Use the same executable for both runs of each pair.
The [pair runner](../../../../tools/science/pairs.fpas) removes `FPAS_SIMD` for automatic selection and sets it to `scalar` for comparison.
It warms each mode once, then alternates the order across three measured pairs.
It captures the detailed output and stops if a process fails or the checksum changes.
Keep the raw logs under `.temp-data/`.

```sh
bin/fpas build --release tools/science/pairs.fpas .temp-data/pairs
bin/fpas build --release --cache-max-mb 0 benchmarks/std/math/dense.fpasproj .temp-data/dense
.temp-data/pairs .temp-data/dense
bin/fpas build --release --cache-max-mb 0 benchmarks/std/signal/signal.fpasproj .temp-data/signal
.temp-data/pairs .temp-data/signal signal-fir
bin/fpas profile run --output .temp-data/dense.json benchmarks/std/math/dense.fpasproj
```

Append `.exe` to executable names on Windows.
For other signal cases pass the row name from the table. Use the default mode for the other projects.
Automatic selection includes compiler vectorization. Scalar selection still uses baseline FPASM kernels.
See the [signal measurements](#signal-processing-on-windows) for a separate comparison of FPAS loops and FPASM kernels.

## Process time

Each cell gives the median and the observed minimum and maximum in milliseconds, including process startup and output.
The host also ran build and profiling jobs. Treat overlapping ranges as inconclusive.
These results compare modes on each target. They do not rank operating systems or isolate the cost of the virtual machine.

| Workload | Checksum | Windows auto | Windows scalar | Linux auto | Linux scalar |
| --- | ---: | ---: | ---: | ---: | ---: |
| units | 3020215 | 8822.47 (7542.45–10017.57) | 9501.56 (8930.46–10388.91) | 7934.78 (7846.30–8329.84) | 8104.13 (8067.66–8130.72) |
| vectors | 158684 | 77916.46 (74165.28–85357.57) | 72462.96 (71987.81–81202.51) | 74451.18 (73399.91–75781.37) | 74576.24 (74046.31–74676.04) |
| dense | 292521 | 1560.76 (1481.17–1591.70) | 2302.34 (2223.34–2342.96) | 892.78 (886.55–972.44) | 1279.15 (1261.84–1360.23) |
| numerics | 135158425 | 308.04 (305.26–308.48) | 308.56 (307.23–310.43) | 306.35 (302.66–309.56) | 304.36 (301.90–304.66) |
| statistics | 15010736 | 738.50 (736.25–755.50) | 726.74 (720.42–742.70) | 810.15 (722.56–1017.56) | 717.71 (707.57–902.45) |
| physics | 39041849 | 446.35 (399.72–453.01) | 398.49 (397.90–434.52) | 415.60 (414.44–417.59) | 393.79 (392.91–394.16) |
| signal-fft-1k | 464170 | 260.04 (256.74–278.29) | 258.04 (238.06–279.22) | 268.41 (237.08–312.00) | 271.07 (259.54–283.78) |
| signal-fft-16k | 5195000 | 180.30 (154.34–183.47) | 177.72 (145.10–181.52) | 158.27 (154.50–166.21) | 163.55 (159.25–171.21) |
| signal-fir | 82472 | 132.72 (123.68–146.09) | 128.77 (127.77–132.36) | 129.37 (126.80–136.78) | 148.06 (141.79–150.79) |
| signal-biquad | 999994693 | 33.90 (33.72–37.47) | 33.53 (33.42–33.55) | 17.64 (17.13–20.49) | 17.31 (17.21–18.67) |
| signal-convolve | 561 | 112.92 (111.30–115.02) | 119.66 (116.07–127.24) | 104.06 (99.54–107.18) | 107.07 (100.00–109.69) |
| chemistry | 5175852 | 190.90 (187.39–193.77) | 199.00 (197.60–199.19) | 187.30 (177.28–188.21) | 182.90 (177.28–184.78) |
| geography | 750388911 | 111.64 (111.61–112.30) | 110.84 (108.32–113.43) | 107.49 (106.67–113.21) | 107.47 (107.26–111.31) |
| astronomy | 995911959 | 313.09 (312.41–314.67) | 312.57 (310.18–312.78) | 314.89 (311.60–320.30) | 315.83 (315.45–327.49) |

## Selected operations

Times are medians in milliseconds for the whole named section in one invocation.
The scalar and vector studies use one million values each.
The [matrix benchmark](../../../../benchmarks/std/math/dense.fpas) multiplies 256 × 256 matrices.
The large eigenvalue and SVD cases use 32 × 32 and 64 × 32 matrices respectively.
The sparse product uses 196,606 entries in 65,536 rows. Its compressed storage takes 3,669,992 bytes, compared with 32 GiB for dense storage.
See [signal processing](#signal-processing-on-windows) for block sizes and numerical checks.

| Section | Windows auto | Windows scalar | Linux auto | Linux scalar |
| --- | ---: | ---: | ---: | ---: |
| `raw_single_pass` | 9.19 | 14.23 | 8.58 | 13.64 |
| `typed_single_pass` | 863.02 | 899.09 | 920.89 | 1003.30 |
| `soa_pass3` | 7.09 | 64.71 | 7.16 | 30.06 |
| `flat_pass3` | 1828.31 | 1484.88 | 1517.12 | 1503.78 |
| `one_pass_streaming` | 40.29 | 40.05 | 39.76 | 39.80 |
| `ode_backward_euler_linear` | 1.73 | 1.77 | 1.66 | 1.67 |
| `large_matmul` | 33.03 | 621.51 | 23.00 | 318.40 |
| `large_eigen` | 79.19 | 75.46 | 41.72 | 51.01 |
| `large_svd` | 168.59 | 168.63 | 105.88 | 103.26 |
| `large_csr_matvec` | 18.71 | 20.04 | 8.94 | 9.09 |
| `fft_1024_roundtrip` | 102.87 | 101.11 | 113.91 | 107.09 |
| `fft_16k_roundtrip` | 153.43 | 150.76 | 148.20 | 151.35 |
| `fir_64tap_stereo_256` | 113.63 | 109.45 | 124.90 | 143.10 |
| `biquad_stereo_256` | 15.80 | 15.83 | 14.24 | 13.57 |

Contiguous arrays reduce the cost of repeated vector operations on both targets.
The dense matrix product also benefits from automatic vectorization.
A full vector run includes allocation, packing and the comparison algorithms. It cannot predict the cost of a single rotation.
Use [typed quantities](../../std/units.md) at API boundaries and contiguous arrays for bulk calculations.

## Compiler resources

Each row describes a separate uncached build of the benchmark project.
Windows reports elapsed milliseconds and the highest observed compiler working set from 10 ms polling.
Linux reports elapsed milliseconds and maximum resident memory from GNU time.
Sampled peaks can miss short spikes. The signal cases share one executable.

| Project | Windows ms | Peak MiB | File bytes | Linux ms | Peak MiB | File bytes |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| units | 1564 | 189.13 | 866836 | 1320 | 197.75 | 856612 |
| vectors | 1842 | 189.11 | 923156 | 1560 | 197.75 | 913972 |
| dense | 4314 | 62.09 | 1003028 | 2880 | 77.61 | 991708 |
| numerics | 1879 | 67.57 | 981524 | 2140 | 88.68 | 971540 |
| statistics | 2302 | 61.14 | 947220 | 1720 | 83.23 | 938500 |
| physics | 1801 | 189.12 | 995860 | 1630 | 197.75 | 983908 |
| chemistry | 3173 | 75.82 | 1073172 | 2460 | 100.86 | 1057428 |
| geography | 1597 | 68.88 | 889364 | 1510 | 95.48 | 877180 |
| astronomy | 2014 | 83.63 | 981524 | 1990 | 108.45 | 967620 |
| signal | 3092 | 69.02 | 843284 | 3410 | 83.05 | 832052 |

## Runtime resources

These figures come from separate full `fpas profile run` executions in automatic mode.
Allocations count managed allocations over the process lifetime.
Total MiB measures cumulative allocated bytes. Heap and resident columns show peaks in MiB.
A process profile includes setup and output. Use the [block allocation check](#streaming-allocation-and-deadlines) for the streaming path.

| Workload | Windows allocations | Total MiB | Heap | Resident | Linux allocations | Total MiB | Heap | Resident |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| units | 13000801 | 1437.50 | 477.05 | 526.86 | 13000801 | 1437.50 | 477.05 | 606.99 |
| vectors | 62002579 | 7238.09 | 1176.01 | 1284.46 | 62002579 | 7238.09 | 1176.01 | 1550.13 |
| dense | 277105 | 233.34 | 8.55 | 23.02 | 277105 | 233.34 | 8.55 | 82.05 |
| numerics | 1727580 | 157.34 | 6.02 | 13.89 | 1727580 | 157.34 | 6.02 | 81.87 |
| statistics | 150744 | 42.38 | 5.53 | 15.43 | 150744 | 42.38 | 5.53 | 82.24 |
| physics | 2466479 | 221.13 | 5.71 | 14.46 | 2466479 | 221.13 | 5.71 | 97.68 |
| signal-fft-1k | 35452 | 50.17 | 4.09 | 12.67 | 35452 | 50.17 | 4.09 | 86.78 |
| signal-fft-16k | 1085 | 34.59 | 4.78 | 12.60 | 1085 | 34.59 | 4.78 | 20.04 |
| signal-fir | 1396 | 0.16 | 0.16 | 8.02 | 1396 | 0.16 | 0.16 | 20.04 |
| signal-biquad | 4457 | 0.46 | 0.46 | 8.35 | 4457 | 0.46 | 0.46 | 20.04 |
| signal-convolve | 868 | 0.11 | 0.11 | 7.94 | 868 | 0.11 | 0.11 | 20.04 |
| chemistry | 1032122 | 99.11 | 4.07 | 13.05 | 1032122 | 99.11 | 4.07 | 105.44 |
| geography | 497880 | 45.76 | 4.05 | 12.78 | 497882 | 45.76 | 4.05 | 84.16 |
| astronomy | 1858972 | 174.69 | 4.04 | 12.81 | 1858972 | 174.69 | 4.04 | 103.26 |

## Kernel selection

- The compiler already vectorizes suitable matrix and component loops. Keep these loops in FPAS.
- [Jacobi rotations](../../std/math/linear/spectral.md) update two columns with shared coefficients and a fixed operation order.
  The FPASM kernel handles the measured inner loop. Validation, iteration limits and convergence remain in FPAS.
- [FFT butterflies](../../std/math/transforms.md) and [filter delay lines](../../std/signal.md) use bounded spans.
  The signal tests compare them with direct calculations and with different block partitions.
- The [statistics accumulator](../../std/math/statistics.md) removes one record per sample by batching the Welford updates.
  It retains input order. The [geography workload](../../../../benchmarks/std/geography/geography.fpas) converts angle sums outside the inner loops.
- Retain checked FPAS for physical conversions, parsing, uncertainty propagation, frame selection and solver diagnostics.
  These paths need domain rules and recoverable errors. No measured benefit justified replacing them with unchecked intermediate arithmetic.

## Signal processing on Windows

### CPU measurements

Build [signal.fpas](../../../../benchmarks/std/signal/signal.fpas) with `--release`. Run each case with `--detail`.
The table gives median phase times for five pairs with alternating execution order on Windows x86-64.
The reference uses FPAS loops and checked filter calls. The candidate uses scalar FPASM kernels and prepared filters.
Each pair produced identical checksums. Time excludes setup.

| Case | Work per run | Reference (ms) | Candidate (ms) | Checksum |
| --- | --- | ---: | ---: | ---: |
| `signal-fft-1k` | 1,000 round trips, 1,024 samples | 4016.42 | 74.09 | 464170 |
| Same run | 1,000 Hann window and analysis passes | 1943.86 | 93.45 | Included above |
| `signal-fft-16k` | 64 round trips, 16,384 samples | 5799.17 | 91.06 | 5195000 |
| `signal-fir` | 512 stereo blocks, 64 taps, `float64` | 76.79 | 65.99 | 82472 |
| `signal-biquad` | 2,048 stereo blocks, `float32` | 25.93 | 8.70 | 999994693 |

For 1,024 and 16,384 samples, relative Parseval errors were 1.24e−15 and 2.95e−14.
Maximum reconstruction errors were 5.55e−16 and 7.77e−16.
A split-complex output buffer uses 16,384 B and 262,144 B respectively.
The checked FFT can allocate result wrappers and copy shared arrays.

The FFT kernel permutes values and applies butterfly stages through checked spans.
The FIR kernel processes four taps per group in scalar addition order. The audio biquad keeps two `float64` registers per channel.
A separate five-pair run compared automatic SIMD selection with `FPAS_SIMD=scalar`.
Median times were 73.86 vs 73.20 ms for the 1,024-sample FFT and 9.19 vs 8.87 ms for the biquad.
These measurements give no consistent advantage to an explicit vector variant.

### Streaming allocation and deadlines

For both filters, each block contains 256 stereo frames at 48 kHz. A block lasts 5.33 ms.
The table reports the median of each statistic over five runs. Setup times cover `Prepare` with coefficients already available.
The delay payload excludes input, output and immutable coefficients.

| Filter | Setup | Delay payload | Median block | p99 block | Late calls across five runs |
| --- | ---: | ---: | ---: | ---: | ---: |
| FIR | 19.8 µs | 1,024 B | 125.7 µs | 192.7 µs | 0 / 2,560 |
| Biquad | 10.0 µs | 32 B | 3.8 µs | 5.3 µs | 0 / 10,240 |

Use the [prepared procedure contracts](../../std/signal.md#prepare-a-stream-without-per-block-allocations).
The [native regression](../../../../tests/native/units/signal.fpas) builds [blocks.fpas](../../../../benchmarks/std/signal/blocks.fpas) with `--release`.
It runs the executable with `01` and `64` and reads `FPAS_PROFILE_OUTPUT` after each run.
Each cycle processes both sample widths, flushes and resets both filters.
Both processes recorded 363 managed allocations (68,236 B) and seven native allocations (18,240 B), including startup.
The 63 additional cycles added zero allocations. Timing calls and formatted output stay outside the loop.

The checked functions can allocate an 88 B result wrapper per block.
A filter from `Create(...).Unwrap()` can share storage with its result wrapper.
The prepared path avoids both conditions. Warm up all buffers before measuring steady-state work.

### Resampling filter

Build [resampling.fpas](../../../../benchmarks/std/signal/resampling.fpas) with `--release` and run it without arguments.
The offline probe uses the [mixer conversion cases](../../std/audio/benchmark.md#measure-conversion-artifacts) and a 12 kHz passband control.
Both interpolators use the same source sine and time origin. The probe projects 4,800 mono samples at 48 kHz onto each output frequency.
The input includes the sine before and after the measured interval to exclude startup and tail effects.

The candidate uses 64 Hann-windowed sinc taps, normalized per phase for unit DC gain.
The cutoff is 0.45 times the lower sample rate. Integer phase stepping uses 160 phases at 44.1 kHz and one at 96 kHz.

| Source rate | Tone | Measured frequency | Linear amplitude | Sinc amplitude |
| --- | ---: | ---: | ---: | ---: |
| 44.1 kHz | 12 kHz | 12 kHz | 0.77892809 | 0.99998896 |
| 44.1 kHz | 12 kHz | 15.9 kHz image | 0.10884259 | 0.00000767 |
| 96 kHz | 12 kHz | 12 kHz | 1.00000000 | 1.00007562 |
| 96 kHz | 30 kHz | 18 kHz alias | 1.00000000 | 0.00004234 |

After one warmup, median conversion times over 15 trials ranged from 1.30 to 1.32 ms per 100 ms of mono input.
The bank uses 81,920 B at 44.1 kHz and 512 B at 96 kHz.
The filter meets the 0.001 amplitude tolerance for these cases. It requires up to 32 future input samples.
Use it as an offline reference. The live mixer keeps linear interpolation and its current latency.

### Offline Vulkan batch

The internal [Vulkan compute](../../std/graphics/vulkan/compute.md) implementation supports integer offset correction.
The [offline probe](../../../../benchmarks/std/signal/offline.fpas) subtracts 128 from unsigned 8-bit PCM values stored in 32-bit slots.
It checks all results against the CPU implementation and verifies both output sentinels.
The measurements apply only to this operation. The internal shader set has no FFT or filter shader.

1. Copy `src/fpas/std` into a temporary directory.
2. In the copy, add `Std.Graphics.Vulkan.Compute`, `Std.Graphics.Vulkan.Compute.Device`, `Std.Graphics.Vulkan.Driver` and `Std.Graphics.Vulkan.Model` to `core.fpasproj` exports.
3. Build the probe with `--release` and select that copy with `--std-root`.
4. Run on a Vulkan compute device. Keep the published SDK unchanged.

The probe reuses one device session and runs one warmup and 15 trials per size.
End-to-end Vulkan time includes pipeline and buffer setup, transfers, dispatch, synchronization, readback and sentinel checks.
The dispatch column uses GPU timestamps. CPU time includes output allocation.

| Samples | Median CPU | Median Vulkan end to end | Median GPU dispatch |
| ---: | ---: | ---: | ---: |
| 1,024 | 6.1 µs | 4,024.7 µs | 1.16 µs |
| 65,536 | 286.7 µs | 7,332.4 µs | 4.68 µs |
| 1,048,576 | 4,687.4 µs | 56,416.2 µs | 110.04 µs |

Keep PCM correction on the CPU for host-resident batches of these sizes.
The transfer and setup costs exceed the dispatch savings. Playback has no dependency on GPU completion.

### Device playback

The Windows [playback benchmark](../../../../benchmarks/std/audio/playback.fpas) used the [chimes example](../../../../examples/std/audio/chimes.fpas) with `--release` and `--device`.
The mixer muted its output before playback. The endpoint ran at 48 kHz stereo with a 480-frame period and a 1,056-frame buffer.
The block limit was 256 frames.

The 10.0106106 s run delivered 480,480 frames in 2,002 blocks and processed 100 commands.
Across 1,001 full blocks the median mix time was 1.3285 ms, p99 was 2.6137 ms and the maximum was 3.7615 ms.
The session recorded zero late calls, zero starved frames and zero device underruns.
This checks the playback baseline independently of the offline filter timings.
