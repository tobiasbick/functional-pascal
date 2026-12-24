# Vectors, SIMD and GPU compute results

This report records the verified x86-64 Windows and x86-64 Linux (WSL2 Ubuntu, GCC 15.2.0; native Linux, GCC 16.2.1) results and phase decisions for the [vectors proposal](README.md).
CPU benchmarks used release builds (`--release`) on an AMD Ryzen AI 9 HX PRO 370 CPU (SSE2, AVX2).
Physical GPU measurements used an AMD Radeon 890M integrated GPU on Windows (Vulkan 1.0, `DeviceType = 1`, 64-bit timestamps with 10 ns period) and an Intel HD Graphics 500 integrated GPU on native Linux (Apollo Lake GT1, Mesa `vulkan-intel` 26.3.1, `vulkan-icd-loader` 1.4.363.0, `DeviceType = 1`, 36-bit timestamps with 52.08 ns period, paired with an Intel Celeron N3350 CPU supporting SSE2/SSE4.2 without AVX2).
WSL2 Linux Vulkan runs used the Mesa Lavapipe software device (`DeviceType = 4`, 64-bit timestamps with 1 ns period) for functional verification only.

## Summary of phase decisions

| Phase | Outcome | Decision |
| --- | --- | --- |
| 1. [Linear algebra](math.md) | Implemented `Std.Math.Linear` (`Vector2/3/4`, `Matrix3/4`, `Quaternion`, 80 routines), 34 unit tests, example, benchmark and handbook docs | Shipped `float64` public API; kept integer physics and pixel rounding separate |
| 2. [Native storage and automatic SIMD](compiler.md) | Shipped `Op.FloatSqrt`/`FloatAbs`, `MXCSR` elision, `GetField` CSE, leaf inlining, option-record SROA, inline scalar `float32` SSE2, and SSE2/AVX2 `VectorLoop` with runtime `CPUID`/`XGETBV` and `FPAS_SIMD` | Retained all compiler optimizations; deferred inline record arrays |
| 3. [Explicit CPU SIMD](simd.md) | Fixed 73 GB shared-root COW bottleneck in `Std.Audio.Mixer.Render.Mix` and added stereo unit-rate widening block fast path; compared explicit record wrappers against automatic SIMD | Retained internal stereo fast path; omitted public `Std.Simd` and deferred primitive SIMD types |
| 4. [Vulkan compute](compute.md) | Implemented internal `Std.Graphics.Vulkan.Compute*` (headless device, pure-FPAS SPIR-V 1.0 shaders + strict validator, `AddOffset` + sentinel checks, `ParticleStep` + 3-path offscreen renderer), fixed `HOST_CACHED` readback and runtime `Reuse.Unique` settle storm | Confirmed GPU direct draw beats CPU + upload across all tested particle counts (`N = 256..262144`); kept compute internal until a second GPU workload; deferred FPAS-to-SPIR-V backend (4.5) |

## Phase 1 and Phase 2.2: Linear algebra and scalar SSA

In `benchmarks/std/math/linear.fpas`, adding `Op.FloatSqrt`, `Op.FloatAbs`, whole-program `MXCSR` elision, `GetField` CSE, leaf inlining, and `SroaJoins.ThreadConstBranches` removed all inner-loop record allocations:

- `math-linear` (`--release`): **10.38× faster** overall with zero loop allocations.
- All 34 unit tests in `tests/fpas/std/math-tests.fpasproj` pass.

## Phase 2.1 and inline `float32` SSE2

Layout comparison (`--release`, `dot3` across `N = 256 / 65536 / 1048576`):

| Layout | `N = 256` | `N = 65536` | `N = 1048576` (>LLC) |
| --- | ---: | ---: | ---: |
| Record array (`array of Vec3`) | 3.97 ns/op | 6.80 ns/op | 22.48 ns/op |
| Separate component arrays (SoA) | 5.26 ns/op | 5.33 ns/op | 5.39 ns/op (4.17× faster >LLC) |
| Interleaved primitive array | 6.65 ns/op | 6.70 ns/op | 6.76 ns/op |

Scalar `float32` profiling revealed runtime calls (`FpnNumberOp`, `FpnNumberCompare`, `FpnNumberConvert`) costing `25.73 ns/op` on `f32_saxpy`.
Emitting inline scalar SSE2 (`ADDSS`/`SUBSS`/`MULSS`/`DIVSS`/`UCOMISS`/`CVTSI2SS`) with cold `FP5101` stubs improved:

- `f32_saxpy` (scalar): `25.73 ns/op` to `3.45 ns/op` (**7.45× faster**).
- Vulkan `sprites` benchmark (`--release`):
  - `sprites = 1`: `work_ns` `429 µs` to `156 µs` (**2.75× faster**).
  - `sprites = 1000`: `work_ns` `2.71 ms` to `1.61 ms` (**1.68× faster**).
  - `sprites = 10000`: `work_ns` `19.08 ms` to `7.29 ms` (**2.62× faster**; `thread_ns` `19.47 ms` to `8.97 ms`).

## Phase 2.3 and 2.4: Automatic SSE2 and AVX2 loop vectorization

Identical release binary measured under `FPAS_SIMD=scalar`, `FPAS_SIMD=sse2`, and default `auto` (AVX2), with bit-for-bit identical results:

| Kernel | `N` | Scalar (`FPAS_SIMD=scalar`) | SSE2 (`FPAS_SIMD=sse2`) | AVX2 (`auto`) | Speedup (AVX2 vs scalar) |
| --- | ---: | ---: | ---: | ---: | ---: |
| `f64_saxpy` | 256 | 2.85 ns/op | 0.229 ns/op | 0.150 ns/op | 19.0× (1.52× vs SSE2) |
| `f64_saxpy` | 65,536 | 2.83 ns/op | 0.210 ns/op | 0.158 ns/op | 17.9× (1.33× vs SSE2) |
| `f64_saxpy` | 4,194,304 (>LLC) | 2.86 ns/op | 0.443 ns/op | 0.685 ns/op | 6.5× SSE2 (memory-bound) |
| `f32_saxpy` | 256 | 3.45 ns/op | 0.151 ns/op | 0.145 ns/op | 23.8× (177× vs baseline) |
| `f32_saxpy` | 65,536 | 3.41 ns/op | 0.121 ns/op | 0.0746 ns/op | 45.8× (1.63× vs SSE2; 345× vs baseline) |

Conformance suite `Tests.Native.Numerics.VectorLoops` verifies bit-for-bit agreement across `scalar`, `sse2`, `auto`, and debug builds, signed zeros, subnormals, ties-to-even rounding, widening loads, offset slices, shared snapshots, aliasing, `INT64_MAX`, and exact lane-by-lane overflow and bounds failure order.

## Phase 3: Audio mixer and explicit SIMD comparison

Profiling `Std.Audio.Mixer.Render.Mix` uncovered a shared-root copy-on-write loop (`49,975,929` allocations / `73.06 GB` in 1,011 calls) when mutating borrowed `var Sum` and `var Tracks.Slots`.
Hoisting local accumulators and adding the stereo unit-rate widening fast path produced bit-for-bit identical output checksums (`27.802995143458247`, `-0.011555541423149407`) with zero extra allocations:

- `Std.Audio.Mixer.Render.Mix` allocations: `49.98M` (`73.06 GB`) to `38.5K` (`12.18 MB`, **6,000× less memory**).
- Offline `mixer` (`--release`):
  - `clips = 1`: `1.783 ms` to `0.040 ms` (**44.6× faster**).
  - `clips = 32, feeds = 2`: `12.756 ms` to `0.642 ms` (**19.9× faster**; `over: 301` to `0`).
  - `clips = 64, feeds = 0`: `23.706 ms` to `1.206 ms` (**19.7× faster**; `over: 301` to `0`).
- Simulated `playback` (`--release`, `--simulated`): median mix time `5.12–5.55 ms` to `0.886 ms` (**6.0× faster**; `late: 88–208` to `0`).
- Physical Windows WASAPI endpoint `playback --device` (`--release`, 5 s warmup + 10 s measured, 48,000 Hz stereo, `period = 480`, `buffer = 1056`, `block = 256`, 34 active voices, two consecutive runs):
  - Run 1: `frames = 480,480`, `blocks = 2,002`, **`late = 0`**, **`starved = 0`**, **`underruns = 0`**, `mix` median `1.358 ms`, p99 `2.382 ms`, max `3.216 ms`, peak RSS `19.5 MiB`.
  - Run 2: `frames = 480,000`, `blocks = 2,000`, **`late = 0`**, **`starved = 0`**, **`underruns = 0`**, `mix` median `1.094 ms`, p99 `2.353 ms`, max `3.761 ms`, peak RSS `19.0 MiB`.
  - All 5 device tests in `tests/fpas/std/audio-tests.fpasproj --filter Device` pass.
- 32 stereo 48 kHz voices (256 frames, stereo block fast path): `254.29 µs` (scalar) to `36.61 µs` (SSE2) / `36.18 µs` (AVX2, **7.03× faster**, bit-for-bit identical).

Explicit record wrapper comparison (`Float64x2` / `Float32x4` records vs automatic SIMD):

| Workload | Scalar | Explicit record wrapper | Auto-vectorized AVX2 |
| --- | ---: | ---: | ---: |
| Stereo widening mix (`N = 512`) | 13.33 ns/op | 7.90 ns/op | 0.237 ns/op (33× faster than records) |
| Particle integration (`N = 16384`) | 13.48 ns/op | 14.22 ns/op | 0.135 ns/op (105× faster than records) |
| Particle integration (`N = 262144`) | 13.57 ns/op | 14.13 ns/op | 0.785 ns/op (18× faster than records) |

Because automatic SSE2/AVX2 already reaches hardware throughput on contiguous arrays and outperforms record wrappers by 18×–105×, `Std.Simd` is omitted and primitive SIMD types are deferred.

## Phase 4: Vulkan compute and particle crossover

All Phase 4 verification checks pass on the physical Radeon 890M Vulkan GPU (`Tests.Native.Graphics.Contracts.VulkanComputeDispatchAndParticles`):

- Strict SPIR-V 1.0 validation rejects malformed headers, wrong stages, mismatched local sizes, missing bindings, missing bounds guards, and trailing words before pipeline creation.
- Kernel 1 (`AddOffset`, `LocalSize = 64`) passes for `N = 0, 1, 63, 64, 65, 1024` with intact leading and trailing sentinel values and typed errors on invalid limits.
- Kernel 2 (`ParticleStep`, `N = 257`, 60 steps from fixed seed) matches the CPU `float32` reference within `1e-4` and produces matching offscreen 400×400 RGBA8 pixels across CPU+Upload+Draw, GPU+Readback+Draw, and GPU+DirectDraw.
- **Khronos Vulkan validation layers (Vulkan SDK 1.4.370.0):** both `tests/native/graphics/compute.fpas` and `Tests.Native.Graphics.Renderer.OffscreenPixels` (384 offscreen pixel comparisons, `FPAS_TEST_VULKAN=yes`) passed with **zero errors, zero warnings and zero synchronization hazards** under `VK_LAYER_KHRONOS_validation` (`validate_core`, `check_image_layout`, `check_command_buffer`, `check_object_in_use`, `check_query`, `check_shaders`, `validate_sync`, `syncval_full_validation`, `syncval_shader_accesses_heuristic`).
- **`spirv-val --target-env vulkan1.0`:** all four pure-FPAS generated SPIR-V 1.0 modules (`AddOffset`, `ParticleStep`, `ParticleVertex`, `ParticleFragment`) passed Khronos `spirv-val` cleanly with zero errors or warnings.

Two additional bottlenecks discovered and fixed during Phase 4 benchmarking:

1. `Std.Graphics.Vulkan.Memory`: selecting `HOST_CACHED` memory for `Usage.Readback` sped up `GPU+Readback+Draw` at `N = 65536` from `77.36 ms` to `1.68 ms` (**46× faster**).
2. `Native.Runtime.Heap.Reuse.Unique`: skipping speculative `Policy.Settle` on `ObjectState = 1` (deferred drops from live container mutations) eliminated an `O(N²)` settle storm (`75,349` settles to `0` settles; `29,000 ms` to `46 ms`, **630× faster** on 32,768-record array updates; covered by `Tests.Native.Runtime.SerialArc.UpdatesLargeRecordArrayWithoutSettleStorm`).

Offscreen 400×400 particle simulation and draw crossover (`tests/native/graphics/compute_measure.fpas`, `--release`, 15 paired interleaved steady-state frames, pipeline creation measured separately at `17.1 ms` cold / `0.24–0.32 ms` warm):

| Particles `N` | CPU-AoS + Upload + Draw | CPU-SoA (AVX2) + Upload + Draw | GPU + Readback + Draw | GPU + DirectDraw | Direct vs AoS | Direct vs SoA-AVX2 | Direct vs Readback | GPU timestamp (Direct) | Peak device memory |
| ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| 256 | 191.4 µs (3.4% MAD) | 133.5 µs (3.3% MAD) | 226.5 µs (3.5% MAD) | 108.3 µs (3.8% MAD) | 1.77× | 1.23× | 2.09× | 5.1 µs | 1.02 MiB |
| 512 | 267.4 µs (5.5% MAD) | 156.8 µs (5.3% MAD) | 224.8 µs (2.5% MAD) | 113.2 µs (5.5% MAD) | 2.36× | 1.39× | 1.99× | 5.7 µs | 1.04 MiB |
| 1,024 | 359.2 µs (2.3% MAD) | 185.3 µs (3.2% MAD) | 242.3 µs (4.4% MAD) | 117.3 µs (5.2% MAD) | 3.06× | 1.58× | 2.07× | 6.8 µs | 1.07 MiB |
| 2,048 | 598.6 µs (1.7% MAD) | 256.0 µs (2.5% MAD) | 257.1 µs (4.6% MAD) | 117.5 µs (7.7% MAD) | 5.09× | 2.18× | 2.19× | 8.7 µs | 1.13 MiB |
| 4,096 | 1,144.0 µs (3.5% MAD) | 376.9 µs (3.1% MAD) | 329.8 µs (11.5% MAD) | 128.1 µs (12.0% MAD) | 8.93× | 2.94× | 2.57× | 14.1 µs | 1.25 MiB |
| 8,192 | 2,159.2 µs (4.3% MAD) | 698.4 µs (8.8% MAD) | 438.9 µs (8.3% MAD) | 157.6 µs (12.9% MAD) | 13.70× | 4.43× | 2.78× | 25.7 µs | 1.50 MiB |
| 16,384 | 4,216.1 µs (3.0% MAD) | 1,263.7 µs (7.5% MAD) | 509.4 µs (7.3% MAD) | 189.9 µs (8.7% MAD) | 22.20× | 6.65× | 2.68× | 49.6 µs | 2.00 MiB |
| 32,768 | 9,291.8 µs (3.6% MAD) | 2,221.8 µs (2.5% MAD) | 977.4 µs (3.1% MAD) | 291.9 µs (18.9% MAD) | 31.83× | 7.61× | 3.35× | 89.3 µs | 3.00 MiB |
| 65,536 | 20,530.2 µs (3.9% MAD) | 4,578.1 µs (4.8% MAD) | 1,682.9 µs (5.2% MAD) | 408.6 µs (8.8% MAD) | 50.25× | 11.20× | 4.12× | 192.0 µs | 5.00 MiB |
| 262,144 | 160,251.5 µs (3.1% MAD) | 18,190.7 µs (10.6% MAD) | 5,392.4 µs (7.3% MAD) | 1,098.5 µs (11.9% MAD) | 145.88× | 16.56× | 4.91× | 771.3 µs | 17.00 MiB |

Crossover and fallback policy:

- **Direct draw wins at every tested count (`N >= 256`):** folding compute dispatch and a `COMPUTE -> VERTEX_INPUT` barrier into the draw submission removes host mapping and upload completely (`0 B/frame`). Above `N = 2,048`, GPU direct draw exceeds 2× even against AVX2-vectorized SoA CPU simulation; at `N = 262,144`, it stays at `1.10 ms` while CPU-SoA misses a 60 Hz budget (`18.19 ms`).
- **Readback loses below `N = 4,096`:** `GPU+Readback+Draw` trails `CPU-SoA+Upload+Draw` at `N <= 2,048` due to the extra submission and two-way transfer, confirming that GPU compute pays off when state stays on the device.
- **Fallback policy:** when Vulkan compute or a combined graphics+compute queue is unavailable, keep the CPU-SoA auto-vectorized particle path and standard drawing path active without failing.
- **Phase 4.5 (FPAS-to-SPIR-V backend):** deferred. All four fixed SPIR-V 1.0 shaders and their validator fit in 507 lines of pure FPAS (`compute/shaders.fpas`) with zero syntax changes and zero third-party DLLs. A dedicated SPIR-V compiler backend is not justified until many independent compute kernels exist.

## Linux x86-64 verification (WSL2 Ubuntu)

A clean checkout on the WSL2 Linux filesystem (`./verify quick`, GCC 15.2.0) built and checked all **57/57** workspace projects.

Verified Linux x86-64 test suites:

- `math-tests`: 34 passed, 0 failed.
- `audio-tests`: 82 passed, 0 failed.
- `graphics-tests`: 37 passed, 0 failed.
- `game-tests`: 157 passed, 0 failed.
- `tests/fpas/runtime/layout.fpas`: passed.
- `Tests.Native.Numerics`: 22 passed, 0 failed (including `VectorLoops` across `scalar`, `sse2`, `auto` and debug builds under SysV ABI).
- `Tests.Native.Graphics`: 10 passed, 0 failed (including `VulkanComputeDispatchAndParticles` on Lavapipe `DeviceType = 4`, `FixedShaderInterfaces` and `OffscreenPixels`).
- `Tests.Native.Runtime.SerialArc`: 11 passed, 0 failed (including `UpdatesLargeRecordArrayWithoutSettleStorm`).
- `compiler-tests` targeted (`CodeGenerationCannotReportLanguageErrors`, `docs/pascal/std/math`): passed.

Linux x86-64 release benchmarks (`--release`, bit-for-bit identical outputs to Windows across `scalar`, `sse2` and `auto`):

| Workload | Metric | Scalar (`FPAS_SIMD=scalar`) | SSE2 (`FPAS_SIMD=sse2`) | AVX2 (`auto`) | Notes |
| --- | --- | ---: | ---: | ---: | --- |
| `f64_saxpy` (`N = 256`) | ns/op | 2.931 | 0.231 | 0.152 | 19.3× vs scalar (1.52× vs SSE2) |
| `f64_saxpy` (`N = 65,536`) | ns/op | 2.941 | 0.203 | 0.106 | 27.7× vs scalar (1.91× vs SSE2) |
| `f64_saxpy` (`N = 4,194,304`, >LLC) | ns/op | 2.680 | 0.446 | 0.454 | 6.0× (memory-bound) |
| `f32_saxpy` (`N = 256`) | ns/op | 3.316 | 0.144 | 0.140 | 23.7× vs scalar |
| `f32_saxpy` (`N = 65,536`) | ns/op | 3.237 | 0.122 | 0.0756 | 42.8× vs scalar (1.62× vs SSE2) |
| `audio mixer` (`clips = 1`) | median / p99 | — | — | 0.041 / 0.077 ms | `over = 0`, exact checksum |
| `audio mixer` (`clips = 32, feeds = 2`) | median / p99 | — | — | 0.631 / 0.674 ms | `over = 0`, exact checksum `27.802995143458247` |
| `audio mixer` (`clips = 64`) | median / p99 | — | — | 1.264 / 1.392 ms | `over = 0`, exact checksum `-0.011555541423149407` |

`math-linear` produced the exact Windows checksum (`52607876075`).
On the Lavapipe software Vulkan device (`DeviceType = 4`), `VulkanComputeDispatchAndParticles` passed all shader, sentinel and 60-step particle checks; software device timings are excluded from physical GPU crossover claims.

## Native physical-GPU Linux Vulkan verification

On native x86-64 Linux (GCC 16.2.1, Intel Celeron N3350 without AVX2, physical Intel HD Graphics 500 GPU with Mesa `vulkan-intel` 26.3.1, `DeviceType = 1`, `MaxStorage = 4294967295`, `MaxWG = 1024`, 36-bit timestamps with `52.08 ns` period):

- `sh ./verify quick` built and checked all **57/57** workspace projects.
- `Tests.Native.Numerics.VectorLoops` passed on the non-AVX2 CPU, confirming the automatic `CPUID`/`XGETBV` fallback to SSE2.
- `Tests.Native.Graphics.Contracts.VulkanComputeDispatchAndParticles` and `tests/native/graphics/compute.fpas` (`--release`) passed on the physical Intel HD Graphics 500 device (`DeviceType = 1`), covering SPIR-V validation, `AddOffset` sentinels, 60-step `ParticleStep` accuracy (`<= 1e-4`), and matching 400×400 RGBA8 pixels across all three draw paths.

Offscreen 400×400 particle simulation and draw crossover on native Linux (`tests/native/graphics/compute_measure.fpas`, `--release`, 15 paired interleaved steady-state frames, pipeline creation `14.74 ms` cold / `2.74–7.87 ms` warm; crossover and GPU timestamps confirmed across two consecutive runs):

| Particles `N` | CPU-AoS + Upload + Draw | CPU-SoA (SSE2) + Upload + Draw | GPU + Readback + Draw | GPU + DirectDraw | Direct vs AoS | Direct vs SoA-SSE2 | Direct vs Readback | GPU timestamp (Direct) | Peak device memory |
| ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| 256 | 2,297.7 µs (38.8% MAD) | 2,047.9 µs (44.1% MAD) | 4,172.4 µs (43.3% MAD) | 785.0 µs (29.7% MAD) | 2.93× | 2.61× | 5.32× | 35.1 µs | 0.68 MiB |
| 512 | 4,233.7 µs (53.0% MAD) | 3,175.0 µs (60.7% MAD) | 3,545.2 µs (41.3% MAD) | 1,099.0 µs (28.6% MAD) | 3.85× | 2.89× | 3.23× | 45.2 µs | 0.70 MiB |
| 1,024 | 3,251.9 µs (21.4% MAD) | 1,835.1 µs (24.4% MAD) | 5,092.8 µs (59.3% MAD) | 1,104.7 µs (26.6% MAD) | 2.94× | 1.66× | 4.61× | 52.3 µs | 0.73 MiB |
| 2,048 | 18,490.6 µs (39.9% MAD) | 3,333.7 µs (41.5% MAD) | 3,689.0 µs (35.5% MAD) | 1,106.2 µs (20.6% MAD) | 16.72× | 3.01× | 3.33× | 83.7 µs | 0.79 MiB |
| 4,096 | 20,017.5 µs (47.6% MAD) | 4,123.1 µs (17.5% MAD) | 2,670.7 µs (14.3% MAD) | 1,021.1 µs (23.1% MAD) | 19.60× | 4.04× | 2.62× | 129.6 µs | 0.91 MiB |
| 8,192 | 25,500.3 µs (13.8% MAD) | 4,946.0 µs (17.8% MAD) | 3,522.0 µs (21.9% MAD) | 1,177.4 µs (27.5% MAD) | 21.66× | 4.20× | 2.99× | 243.5 µs | 1.16 MiB |
| 16,384 | 40,769.2 µs (22.0% MAD) | 11,066.3 µs (37.6% MAD) | 7,981.5 µs (41.6% MAD) | 1,297.8 µs (16.3% MAD) | 31.41× | 8.53× | 6.15× | 483.5 µs | 1.66 MiB |
| 32,768 | 78,948.6 µs (12.6% MAD) | 25,405.1 µs (18.3% MAD) | 20,281.5 µs (35.0% MAD) | 2,228.8 µs (16.8% MAD) | 35.42× | 11.40× | 9.10× | 1,032.0 µs | 2.66 MiB |
| 65,536 | 195,129.3 µs (16.3% MAD) | 41,357.4 µs (31.4% MAD) | 25,703.3 µs (25.5% MAD) | 4,554.7 µs (32.8% MAD) | 42.84× | 9.08× | 5.64× | 2,028.4 µs | 4.66 MiB |
| 262,144 | 1,063,325.8 µs (3.7% MAD) | 153,600.1 µs (14.2% MAD) | 48,053.0 µs (25.3% MAD) | 21,784.7 µs (3.9% MAD) | 48.81× | 7.05× | 2.21× | 20,443.2 µs | 16.66 MiB |

Native Linux crossover findings match the Windows decision:

- **Direct draw wins at every tested count (`N >= 256`):** `GPU + DirectDraw` stays `1.66×–11.40×` faster than `CPU-SoA (SSE2) + Upload + Draw`, `2.93×–48.81×` faster than `CPU-AoS + Upload + Draw`, and `2.21×–9.10×` faster than `GPU + Readback + Draw` with `0 B/frame` transfer.
- **Readback loses below `N = 4,096`:** `GPU + Readback + Draw` trails `CPU-SoA (SSE2) + Upload + Draw` at `N <= 2,048` and pulls ahead from `N = 4,096` onward, matching the Windows crossover point.
- **60 Hz budget (`16.67 ms`):** `GPU + DirectDraw` stays within budget through `N = 65,536` (`4.55 ms`, GPU timestamp `2.03 ms`) before becoming GPU-bound at `N = 262,144` (`21.78 ms`, GPU timestamp `20.44 ms`); `CPU-SoA (SSE2)` misses 60 Hz at `N = 32,768` (`25.41 ms`) and takes `153.60 ms` at `N = 262,144`.

## Open and untested targets

None. All planned x86-64 Windows and Linux targets (CPU SIMD, physical audio output, Khronos Vulkan validation layers, `spirv-val`, and physical GPU Vulkan timing on Windows and Linux) are verified.
