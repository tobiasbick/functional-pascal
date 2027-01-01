# Benchmarks

Run the FPAS benchmark project to measure compiler self-build time, workload run time,
managed heap allocations, ARC, and native executable size.

## Running benchmarks

Build the [benchmark project](../../../../benchmarks/runner/benchmarks.fpasproj) and start the executable
from the repository root.

```sh
bin/fpas build benchmarks/runner/benchmarks.fpasproj .temp-data/benchmarks
.temp-data/benchmarks
.temp-data/benchmarks --report json --output .temp-data/baseline.json
.temp-data/benchmarks --group std --quick --save-profiles .temp-data/profiles
.temp-data/benchmarks --only collections --only strings --iterations 5
```

On Windows, build `.temp-data/benchmarks.exe` and start `.\.temp-data\benchmarks.exe`.

The runner creates a temporary directory under `.temp-data/benchmark-runs/` and removes it on exit.
The runner builds the default workloads with `--release --cache-max-mb 0` and an isolated cache directory.
The optional [project and source comparison](#project-and-source-builds) also measures builds with a persistent cache.
The runner removes `FPAS_PROFILE_OUTPUT` and `FPAS_PROFILE_PHASES` from timed child processes.
A separate profiled run collects allocation and ARC counters.
The runner reads the profile files after the last child exits.
This keeps the memory used to parse earlier reports out of later launch measurements.
The runner measures elapsed time with the monotonic nanosecond clock.
The interval includes process startup, output capture and shutdown.
The CPU counter reads occur outside this interval.

### Stage 1 self-build

The `self-build` group measures the published compiler. To measure the
bootstrap step on Linux, run the following commands after `./bootstrap.sh`.
GNU Time reports peak resident memory in KiB and elapsed time in seconds.
The runtime reports managed heap bytes separately.

```sh
mkdir -p .temp-data
r="$PWD/.bootstrap/build/linux/native"
FPAS_NATIVE_ARC_STATS=1 /usr/bin/time -f 'max RSS %M KiB, elapsed %e s' \
  "$r/stage1" --std-root src/fpas/std --progress off build --release \
  --cache-max-mb 0 --cache-dir .temp-data/stage1-cache \
  src/fpas/compiler/fpas.fpasproj .temp-data/stage1-self-build
cmp .bootstrap/build/linux/host/fpas .temp-data/stage1-self-build
```

On Linux with glibc, repeat the measurement with
`MALLOC_MMAP_THRESHOLD_=65536` before `FPAS_NATIVE_ARC_STATS=1`.
Compare peak RSS and elapsed time. To use this setting for one distribution
build, run `MALLOC_MMAP_THRESHOLD_=65536 ./build.sh dist`.

## Options

| Option | Default | Behavior |
| --- | --- | --- |
| `--report FORMAT` | `text` | Write an aligned table (`text`) or JSON (`json`) to stdout. |
| `--output FILE` | none | Write the UTF-8 JSON report atomically to `FILE`. |
| `--save-profiles DIR` | none | Save full `FPAS_PROFILE_OUTPUT` JSON reports to `DIR`. |
| `--group CATEGORY` | all groups | Select all groups in `compiler`, `runtime`, or `std`. Repeat to select more categories. |
| `--only NAME` | default groups | Select a [workload](#workloads) or [`build-inputs`](#project-and-source-builds). Repeat the option to select more groups. |
| `--iterations N` | `3` | Time `1` through `50` runs per case. The `build-inputs` comparison requires at least `3`. |
| `--warmup N` | `1` | Unprofiled warmup runs before timing each workload (`0` through `10`). |
| `--self-build-iterations N` | `1` | Timed uncached builds for `self-build` (`1` through `10`). |
| `--quick` | off | Pass `--quick` to all selected standalone workloads for fast smoke runs. |
| `--no-profile` | off | Skip the `FPAS_PROFILE_OUTPUT` pass. |
| `--compiler PATH` | `bin/fpas` | Select the compiler executable to measure (`bin/fpas.exe` on Windows). |
| `--baseline PATH` | None | Compare the selected compiler with the compiler at PATH in alternating pairs. |
| `--cpu N` | Inherited | Bind the run to logical processor N, starting at zero. |
| `--timeout-ms MS` | `600000` | Per-command timeout in milliseconds (`1000` through `3600000`). |

Exit status `0` indicates success. Exit status `1` indicates a build, workload, profile,
or file I/O failure. Exit status `2` indicates invalid command-line arguments.

## CPU time and affinity

Use `--cpu N` to select a logical processor available to the runner.
Windows uses a 64-bit mask in the current processor group. Linux uses a 1024-bit mask.
The runner applies the mask before it starts a compiler or workload.
An unavailable index causes a usage error. The parent shell keeps its original affinity.
A single processor can limit parallel workloads. Omit the option for a normal scheduling test.

The [CPU counters](../../../../benchmarks/runner/cpu.fpas) measure user and kernel CPU time.
On Windows, the runner uses a private job and subtracts its own process time.
On Linux, it reads `getrusage(RUSAGE_CHILDREN)` before and after each command.
The counters can report zero for short commands. The number of decimal places indicates the output format only.
On a multicore system, CPU time can exceed elapsed time.

The [graphics](../../std/graphics/benchmark.md) and [audio](../../std/audio/benchmark.md#measure-playback) benchmarks use the same [OS counters](../../../../benchmarks/shared/metrics.fpas).
`ThreadTime` measures the calling thread. `ProcessTime` includes the other threads in the process.
Both return nanoseconds. `PeakBytes` returns the peak resident size of the process in bytes.

## Comparing compilers

Set `--baseline` to the reference executable and `--compiler` to the candidate executable.
Use the same checkout for both. Each compiler uses its own SDK and a separate scratch directory.
For each runtime workload group, each compiler builds one executable.
Each workload case uses the same arguments and checksums for both executables.

The baseline runs first in odd timed pairs. The candidate runs first in even pairs.
The runner uses sibling directories named `baseline` and `measured`.
Their equal lengths keep the workload paths the same size on both sides.
Warmups and allocation profiles stay outside the timed samples.
For `self-build`, each sample is a fresh uncached compiler build.
The runner checks executable size within each compiler's results. The two compilers can produce different sizes.

The table reports median elapsed time and median absolute deviation (MAD) in milliseconds.
MAD is the median distance from the median. A single sample always has zero MAD.
Use several samples and inspect the minimum and maximum for outliers.
The percentage change compares the two elapsed medians relative to the baseline.
A negative value means the candidate took less time. The win count compares individual pairs.

## Workloads

See the [scientific computing benchmarks](benchmark-science.md) for paired release measurements on Windows and Linux.

| Benchmark | Target | Coverage |
| --- | --- | --- |
| `self-build` | [fpas.fpasproj](../../../../src/fpas/compiler/fpas.fpasproj) | Uncached full native compiler self-build and executable size |
| `wire` | [wire.fpasproj](../../../../benchmarks/bootstrap/wire.fpasproj), [wire.fpas](../../../../benchmarks/bootstrap/wire.fpas) | Encode and verify 131,072 compiler cache rows with mixed integer widths, flags and repeated names. Quick mode uses 4,096 rows. The benchmark reports FNV-1a over the encoded rows so that a change to the archive checksum does not affect the result. |
| `pure` | [pure.fpasproj](../../../../benchmarks/language/pure/pure.fpasproj), [pure.fpas](../../../../benchmarks/language/pure/pure.fpas) | `pure` repeats scalar calls with varying inputs. `pure-constants` counts the set bits in a fixed mask. Quick mode uses 2,048 and 16,384 rounds respectively. |
| `collections` | [collections.fpasproj](../../../../benchmarks/std/collections/collections.fpasproj), [collections.fpas](../../../../benchmarks/std/collections/collections.fpas) | List edits, array views, map updates and ranges, sets, queues, dictionaries, and cursor traversal |
| `collections-snapshots` | [snapshots.fpasproj](../../../../benchmarks/std/collections/snapshots.fpasproj), [snapshots.fpas](../../../../benchmarks/std/collections/snapshots.fpas) | [Retain versions](#retained-snapshots) of an ordered map or indexed sequence after each edit |
| `callbacks` | [callbacks.fpasproj](../../../../benchmarks/std/callbacks/callbacks.fpasproj), [callbacks.fpas](../../../../benchmarks/std/callbacks/callbacks.fpas) | Compare a direct loop, a local fold and `Std.Collections.Arrays.Fold`. The copy control changes one element of a shared array in each callback. |
| `functional` | [functional.fpasproj](../../../../benchmarks/std/functional/functional.fpasproj), [functional.fpas](../../../../benchmarks/std/functional/functional.fpas) | Compare an explicit result loop, `Results.Traverse` and eager `Arrays.Map` followed by `Results.Collect`. Each runs on 16,384 integers with and without a failure at item three. |
| `strings` | [strings.fpasproj](../../../../benchmarks/std/text/strings.fpasproj), [strings.fpas](../../../../benchmarks/std/text/strings.fpas) | `Builder`, `Json.Quote`, `Json.Parse`, `Utf8.Decode`, `Utf8.DecodeAt`, and string scanning |
| `values` | [values.fpasproj](../../../../benchmarks/runtime/values.fpasproj), [values.fpas](../../../../benchmarks/runtime/values.fpas) | [Collection values](#collection-values), snapshots and traversal |
| `unicode` | [unicode.fpasproj](../../../../benchmarks/std/text/unicode.fpasproj), [unicode.fpas](../../../../benchmarks/std/text/unicode.fpas) | Normalization, case folding, grapheme counts and UTF-8 decoding for ASCII and mixed scripts |
| `tui` | [tui.fpasproj](../../../../benchmarks/std/ui/tui/tui.fpasproj), [tui.fpas](../../../../benchmarks/std/ui/tui/tui.fpas) | Render frames, clip wide labels, encode full and incremental diffs, lay out a 120×40 dashboard, and edit multiline Unicode text |
| `regex` | [regex.fpasproj](../../../../benchmarks/std/text/regex.fpasproj), [regex.fpas](../../../../benchmarks/std/text/regex.fpas) | Find nonoverlapping matches with captures. Test a failed search with nested repetitions. |
| `dict-remove` | [dict-remove.fpasproj](../../../../benchmarks/runtime/dict-remove.fpasproj), [dict-remove.fpas](../../../../benchmarks/runtime/dict-remove.fpas) | Remove dictionary keys in a permutation until the dictionary is empty |
| `owned-append` | [owned-append.fpasproj](../../../../benchmarks/runtime/owned-append.fpasproj), [owned-append.fpas](../../../../benchmarks/runtime/owned-append.fpas) | Generate an array of resources and check reverse release order |
| `gzip` | [gzip.fpasproj](../../../../benchmarks/std/compress/gzip.fpasproj), [gzip.fpas](../../../../benchmarks/std/compress/gzip.fpas) | Measure compression and decompression on repeated and mixed-entropy JSON inputs, plus streaming chunks |
| `archives` | [archives.fpasproj](../../../../benchmarks/std/compress/archives.fpasproj), [archives.fpas](../../../../benchmarks/std/compress/archives.fpas) | Measure separate encode, decode, write, and read paths for DEFLATE, zlib, Zstandard, ZIP, and TAR |
| `pipes` | [pipes.fpasproj](../../../../benchmarks/std/io/pipes.fpasproj), [pipes.fpas](../../../../benchmarks/std/io/pipes.fpas) | Read 4 KiB writes with one `Pipes.ReadExactly` call and verify each byte |
| `io-transfer` | [transfer.fpasproj](../../../../benchmarks/std/io/transfer.fpasproj), [transfer.fpas](../../../../benchmarks/std/io/transfer.fpas) | Compare [transfer callbacks](#transfer-callbacks) with direct calls and a generic constraint |
| `io-copy` | [copy.fpasproj](../../../../benchmarks/std/io/copy.fpasproj), [copy.fpas](../../../../benchmarks/std/io/copy.fpas) | Compare [bounded copies](#bounded-copies) with direct reads and writes |
| `search` | [search.fpasproj](../../../../benchmarks/std/text/search.fpasproj), [search.fpas](../../../../benchmarks/std/text/search.fpas) | Byte and substring membership, `Strings.IndexOf` with absent and trailing ASCII separators, replacement and trimming |
| `returns` | [returns.fpasproj](../../../../benchmarks/runtime/returns.fpasproj), [returns.fpas](../../../../benchmarks/runtime/returns.fpas) | Return a new record for three inputs out of four. Return an existing record for the fourth input. |
| `membership` | [membership.fpasproj](../../../../benchmarks/runtime/membership.fpasproj), [membership.fpas](../../../../benchmarks/runtime/membership.fpas) | Test 17 constant enum values and integers. Each group of 24 lookups has 17 hits and 7 misses. |
| `integer` | [integer.fpasproj](../../../../benchmarks/runtime/integer.fpasproj), [integer.fpas](../../../../benchmarks/runtime/integer.fpas) | Measure masked products, signed clock offsets, a base-257 identifier, unsigned time conversions, sample phase updates and absolute differences between successive counter values. Each case uses 33,554,432 iterations or 32,768 in quick mode. |
| `recursion` | [recursion.fpasproj](../../../../benchmarks/runtime/recursion.fpasproj), [recursion.fpas](../../../../benchmarks/runtime/recursion.fpas) | Count paths with steps of two, six and ten, then count tree nodes with divisors three and nine. A separate case uses steps of two and three that cannot reuse a result along the first branch. |
| `arrays` | [arrays.fpasproj](../../../../benchmarks/runtime/arrays.fpasproj), [arrays.fpas](../../../../benchmarks/runtime/arrays.fpas) | Stable sorting, filtering, repeated byte and word fills, parallel generation and unchanged byte updates |
| `dictionary` | [dictionary.fpasproj](../../../../benchmarks/runtime/dictionary.fpasproj), [dictionary.fpas](../../../../benchmarks/runtime/dictionary.fpas) | Key and value arrays, paired 32-bit halves in keys and unchanged updates |
| `schema` | [schema.fpasproj](../../../../benchmarks/std/text/schema.fpasproj), [schema.fpas](../../../../benchmarks/std/text/schema.fpas) | Validate valid and invalid nested arrays against a compiled JSON schema |
| `json` | [json.fpasproj](../../../../benchmarks/std/text/json.fpasproj), [json.fpas](../../../../benchmarks/std/text/json.fpas) | Parse and serialize 64 KiB documents. Read JSON Lines in 257-byte chunks and a 1 MiB record with a split CRLF. |
| `numbers` | [numbers.fpasproj](../../../../benchmarks/std/text/numbers.fpasproj), [numbers.fpas](../../../../benchmarks/std/text/numbers.fpas) | Format and parse integers, IEEE floats, and decimals with `Std.Text.Format` and `Std.Text.Parse` |
| `heap` | [heap.fpasproj](../../../../benchmarks/runtime/heap.fpasproj), [heap.fpas](../../../../benchmarks/runtime/heap.fpas) | Replace 4096 live byte arrays across ARC commits and page directory expansions |
| `lifetimes` | [Lifetime workloads](benchmark-lifetimes.md) | Check array copies, nested borrows, graph release, cross-thread messages, cycles, weak promotion and headless MVU |
| `lifetimes-serial` | [Serial control](benchmark-lifetimes.md#serial-control) | Run the same graph and MVU operations in a program without workers |
| `execution` | [execution.fpasproj](../../../../benchmarks/std/execution/execution.fpasproj), [execution.fpas](../../../../benchmarks/std/execution/execution.fpas) | Measure `Std.Execution.Tasks` dispatch and `Std.Execution.Actors` tell/ask throughput across concurrent workers |
| `crypto` | [crypto.fpasproj](../../../../benchmarks/std/crypto/crypto.fpasproj), [crypto.fpas](../../../../benchmarks/std/crypto/crypto.fpas) | Compute SHA-256 and HMAC-SHA-256 digests over a 4 KiB payload |
| `db-sqlite` | [sqlite.fpasproj](../../../../benchmarks/std/db/sqlite.fpasproj), [sqlite.fpas](../../../../benchmarks/std/db/sqlite.fpas) | Measure `Std.Db.Sqlite` file open/close, prepared-statement inserts, WAL transaction batches, and streamed row reads |
| `encoding` | [encoding.fpasproj](../../../../benchmarks/std/encoding/encoding.fpasproj), [encoding.fpas](../../../../benchmarks/std/encoding/encoding.fpas) | Encode and decode a 4 KiB payload with RFC 4648 Base64 |
| `formats` | [formats.fpasproj](../../../../benchmarks/std/encoding/formats.fpasproj), [formats.fpas](../../../../benchmarks/std/encoding/formats.fpas) | Measure separate parsing and writing for CSV, XML, YAML, TOML, and typed `Std.Text.Json.Codec` records |
| `bytes-binary` | [binary.fpasproj](../../../../benchmarks/std/bytes/binary.fpasproj), [binary.fpas](../../../../benchmarks/std/bytes/binary.fpas) | Read 64 KiB of little-endian `uint32` fields with `Std.Bytes.Binary`, round-trip 4 KiB payloads with `Std.Encoding.Hex` and `Std.Encoding.Base32`, and parse, build, and format RFC 9562 v4 and v7 UUIDs |
| `diagnostics` | [diagnostics.fpasproj](../../../../benchmarks/std/diagnostics/diagnostics.fpasproj), [diagnostics.fpas](../../../../benchmarks/std/diagnostics/diagnostics.fpas) | Measure filtered `Std.Diagnostics.Log.EmitLazy`, structured JSON Lines logging with redaction, and nested `Std.Diagnostics.Trace` spans |
| `math` | [math.fpasproj](../../../../benchmarks/std/math/math.fpasproj), [math.fpas](../../../../benchmarks/std/math/math.fpas) | Exercise `Std.Math.Bits` and wrapping integer arithmetic |
| `fpasm` | [search.fpasproj](../../../../benchmarks/fpasm/search.fpasproj), [search.fpas](../../../../benchmarks/fpasm/search.fpas) | Compare portable FPAS, scalar FPASM and SSE2 with the SDK search for equal and different bytes. See [measurements](../compiler/fpasm-benchmarks.md). |
| `casts` | [casts.fpasproj](../../../../benchmarks/fpasm/casts.fpasproj), [casts.fpas](../../../../benchmarks/fpasm/casts.fpas) | Compare [checked numeric conversions](../compiler/fpasm-benchmarks.md#numeric-conversions) in FPAS and FPASM. |
| `atomics` | [atomics.fpasproj](../../../../benchmarks/fpasm/atomics.fpasproj), [atomics.fpas](../../../../benchmarks/fpasm/atomics.fpas) | Compare a mailbox, FPAS cells, raw memory, and [FPASM counters](../compiler/atomic-benchmarks.md) uncontended and with four shared workers |
| `io-workers` | [workers.fpasproj](../../../../benchmarks/std/io/workers.fpasproj), [workers.fpas](../../../../benchmarks/std/io/workers.fpas) | List one directory from four concurrent tasks and verify the number of entries. |
| `lines` | [lines.fpasproj](../../../../benchmarks/std/io/lines.fpasproj), [lines.fpas](../../../../benchmarks/std/io/lines.fpas) | Read short and long CRLF lines from preloaded blocks and a fragmented line from a file |
| `math-linear` | [linear.fpasproj](../../../../benchmarks/std/math/linear.fpasproj), [linear.fpas](../../../../benchmarks/std/math/linear.fpas) | Transform 2D and 3D points, compute 3D dot products, normalize 3D vectors, and rotate by quaternion across batches of 1, 256, and 65,536 values |
| `math-dense` | [dense.fpasproj](../../../../benchmarks/std/math/dense.fpasproj), [dense.fpas](../../../../benchmarks/std/math/dense.fpas) | Measure `Std.Math.Linear.Dense` construction, transpose, vector AXPY/dot, matrix products, LU, Householder QR, and Cholesky on small and large inputs |
| `math-numerics` | [numerics.fpasproj](../../../../benchmarks/std/math/numerics.fpasproj), [numerics.fpas](../../../../benchmarks/std/math/numerics.fpas) | Measure `Std.Math.Rational`, `Std.Math.Numerics` summation, adaptive Simpson integration, damped Newton, cubic splines, and fixed and adaptive ODE solvers |
| `math-statistics` | [statistics.fpasproj](../../../../benchmarks/std/math/statistics.fpasproj), [statistics.fpas](../../../../benchmarks/std/math/statistics.fpas) | Measure `Std.Math.Statistics` streaming vs two-pass summaries, unsorted vs sorted quantiles, simple vs QR regression, distribution tails and sampling, and uncertainty propagation |
| `math-arithmetic` | [arithmetic.fpasproj](../../../../benchmarks/std/math/arithmetic.fpasproj), [arithmetic.fpas](../../../../benchmarks/std/math/arithmetic.fpas) | Measure `Std.Math.BigInteger` parsing, decimal formatting, multiplication, `DivRem`, and `Gcd`, plus `Std.Math.Rational.BigFraction` reduction, addition, and multiplication at 128, 1,024, and 8,192 bits |
| `physics` | [physics.fpasproj](../../../../benchmarks/std/physics/physics.fpasproj), [physics.fpas](../../../../benchmarks/std/physics/physics.fpas) | Measure `Std.Physics` mechanics, gravity, Kepler RK4 and RK45 orbits, and domain formulas (thermodynamics, electricity, fluids, optics, and acoustics) |
| `signal` | [signal.fpasproj](../../../../benchmarks/std/signal/signal.fpasproj), [signal.fpas](../../../../benchmarks/std/signal/signal.fpas) | Split `signal-fft-1k`, `signal-fft-16k`, `signal-fir`, `signal-biquad`, and `signal-convolve` across FFT and filter hot paths |
| `chemistry` | [chemistry.fpasproj](../../../../benchmarks/std/chemistry/chemistry.fpasproj), [chemistry.fpas](../../../../benchmarks/std/chemistry/chemistry.fpas) | Measure `Std.Chemistry` element and isotope lookups, formula parsing, molar mass and solutions, and exact-rational stoichiometry balancing |
| `geography` | [geography.fpasproj](../../../../benchmarks/std/geography/geography.fpasproj), [geography.fpas](../../../../benchmarks/std/geography/geography.fpas) | Measure `Std.Geography` spherical great-circle distances, Karney (2013) WGS 84 inverse and direct geodesics, and ECEF conversions |
| `astronomy` | [astronomy.fpasproj](../../../../benchmarks/std/astronomy/astronomy.fpasproj), [astronomy.fpas](../../../../benchmarks/std/astronomy/astronomy.fpas) | Measure `Std.Astronomy` time-scale conversions, Earth Rotation Angle, equatorial-ecliptic transforms, spherical coordinates, and Kepler, RK4, and RK45 orbit propagation |
| `time` | [time.fpasproj](../../../../benchmarks/std/time/time.fpasproj), [time.fpas](../../../../benchmarks/std/time/time.fpas) | Measure Gregorian calendar dates (`time`), RFC 3339 round-trips (`time-rfc3339`), and embedded TZif v2/v3 lookups (`time-zones`) |
| `units` | [units.fpasproj](../../../../benchmarks/std/units/units.fpasproj), [units.fpas](../../../../benchmarks/std/units/units.fpas) | Compare raw and typed arrays for scaling, addition and packing of 1,000,000 values (65,536 with `--quick`). `units-text` checks parsing, scaling and serialization. |
| `units-vectors` | [vectors.fpasproj](../../../../benchmarks/std/units/vectors.fpasproj), [vectors.fpas](../../../../benchmarks/std/units/vectors.fpas) | Compare SoA `array of float64`, flat `Std.Units.Vectors`, `Std.Math.Linear` wrappers, and typed component records across 1,000,000 2D and 3D positions and velocities (65,536 with `--quick`) |
| `images` | [images.fpasproj](../../../../benchmarks/std/graphics/images.fpasproj), [images.fpas](../../../../benchmarks/std/graphics/images.fpas) | Decode 64×64 RGBA PNG filters, 256×256 Paeth (`png-large`), 128×128 interlaced (`png-adam7`), and a 17×19 RGB JPEG |
| `font-raster` | [font-raster.fpasproj](../../../../benchmarks/std/graphics/font-raster.fpasproj), [font-raster.fpas](../../../../benchmarks/std/graphics/font-raster.fpas) | Rasterize an in-memory 16-glyph curved TTF with `Bake` (`truetype-coverage`) and `BakeSdf` (`truetype-sdf`) |
| `audio-codecs` | [codecs.fpasproj](../../../../benchmarks/std/audio/codecs.fpasproj), [codecs.fpas](../../../../benchmarks/std/audio/codecs.fpas) | Decode WAV, FLAC, and MP3 payloads and run sparse `Audio.Stream.Read` seeking (`audio-stream-seek`) |
| `net` | [net.fpasproj](../../../../benchmarks/std/net/net.fpasproj), [net.fpas](../../../../benchmarks/std/net/net.fpas) | Parse, resolve, format and percent-encode URIs. Parse short and long SSE events and multipart forms offline. |
| `game` | [game.fpasproj](../../../../benchmarks/std/game/game.fpasproj), [game.fpas](../../../../benchmarks/std/game/game.fpas) | Split `game-nav` (128×128 multi-region), `game-physics` (32 bodies), `game-scene` (2,048 sprites), and `game-ui` (6 windows) |
| `io` | [io.fpasproj](../../../../benchmarks/std/io/io.fpasproj), [io.fpas](../../../../benchmarks/std/io/io.fpas) | Exercise `Path` normalization, temp `File` writes, and `Streams.ReadLine` without named pipes |
| `system` | [system.fpasproj](../../../../benchmarks/std/system/system.fpasproj), [system.fpas](../../../../benchmarks/std/system/system.fpas) | Compare `Std.Io.Fs.Mapping` and `FileChannel.ReadAt` on 4 KiB and 4 MiB files, measure contention and wakeups across `Mutex`, `Semaphore`, `Barrier`, and `WaitAny`, record idle timeout CPU use, and measure `Std.Memory.Shared` 4 KiB turn throughput |
| `testing` | [testing.fpasproj](../../../../benchmarks/std/testing/testing.fpasproj), [testing.fpas](../../../../benchmarks/std/testing/testing.fpas) | Measure `Std.Test.Property` generation, shrinking, and JSON replay, plus `Std.Test.Simulation` clock, scheduler, files, and paired network paths |
| `gui` | [gui.fpasproj](../../../../benchmarks/std/ui/gui/gui.fpasproj), [gui.fpas](../../../../benchmarks/std/ui/gui/gui.fpas) | Transform nested `Std.Ui.Gui.Views.View` trees with `Std.Ui.Gui.Mapping.MapView` |

Standalone workloads print one `checksum=<N>` line. The runner verifies that warmup,
timed, and profiled runs produce the same checksum.
Rows in the same group share a build. Count its time and executable size once.
Times include process startup, setup and result checks.
The gzip encoder checks its first output by decoding it.
`gzip-decode` uses the same dynamic Huffman block from GNU gzip for each run.
It checks all 7,424 decoded bytes against the original input.
`gzip-encode` sums compressed sizes. `gzip-stream` verifies every decoded byte in 17 repeated 4 KiB chunks per stream.
`archives` splits compression and archive workloads across twelve cases:
`archives-deflate-encode` and `archives-deflate-decode` (32 KiB repetitive payload; 8 KiB with `--quick`);
`archives-zlib-encode` and `archives-zlib-decode` (384 mixed UTF-8 JSON lines; 96 lines with `--quick`);
`archives-zstd-encode-rep`, `archives-zstd-encode-mixed`, `archives-zstd-encode-incomp` (32 KiB pseudorandom payload from `Std.Math.Random`; 8 KiB with `--quick`), and `archives-zstd-decode` (all three pre-encoded frames);
`archives-zip-write` and `archives-zip-read` (two directories and 12 mixed `Stored` and `Deflated` files; 6 files with `--quick`);
`archives-tar-write` and `archives-tar-read` (two directories and 12 mixed short USTAR and long PAX-path files; 6 files with `--quick`).
Pass `--summary` to run all twelve cases in-process with `Std.Time.MonotonicNanoseconds`, print median, MAD, min, and max timings via `Std.Diagnostics.Benchmark.SummarizeTimings`, and print encoded byte sizes and ratios for the three Zstandard payloads.
`regex-miss` checks that `(a+)+b` fails on 1,024 copies of `a`.
`string-periodic` searches 32 KiB of repeated `ab` for an 8 KiB pattern that ends in `cb`.
It checks a miss and a match at the last possible start.
`tui-clip` fits a wide character and six ASCII letters into eight cells with a long unused suffix.
`tui-encode` encodes a full `200×50` true-color half-block frame with `Frames.Encode`.
`array-parallel` runs repeated `array.GenerateParallel` rounds over independent rows.
`tree-map` updates existing keys in permutation order and checks both the new values and a snapshot.
`list-set` writes across page boundaries and checks the original list.
`list-history` also retains and checks the version before each write.
`list-large` retains versions across 4,096 writes to a list of 524,288 elements.
In quick mode it uses 128 writes and 32,768 elements.
`priority-queue` inserts a permutation and checks the order of every removal.
`unicode-category` looks up character categories across the Unicode code space.
`dict-versions` checks 64 versions of a dictionary with string keys and values.
`schema-unique` checks distinct decimals and a duplicate with a different exponent spelling.
`net-sse` parses SSE comments, IDs, retries, and multi-line events without a socket.
`net-sse-long` checks a 32 KiB UTF-8 data value with CR and LF in separate chunks.
`net-multipart` prepares and parses a two-part multipart form in memory.
`formats` splits parsing and writing across ten cases:
`formats-csv-parse` and `formats-csv-write` (4,000 rows × 8 columns with quoted delimiters, doubled quotes, embedded newlines, and UTF-8; 250 rows with `--quick`);
`formats-xml-parse` and `formats-xml-write` (64 branches × depth 10 with default and shadowed namespaces, attributes, entity escapes, comments, and processing instructions; 8 branches × depth 6 with `--quick`);
`formats-yaml-parse` and `formats-yaml-write` (256 service entries with block and flow sequences and mappings plus quoted number, boolean, and null strings; 24 entries with `--quick`);
`formats-toml-parse` and `formats-toml-write` (200 `[[services]]` entries with dotted keys, tables, inline tables, all four date/time types, and `inf`/`-inf`/`nan` floats; 20 entries with `--quick`);
`formats-json-codec-decode` and `formats-json-codec-encode` (1,500 nested records using `Std.Text.Json.Codec` with a required integer, optional string, string array, nested record, and fieldless enum; 100 records with `--quick`).
Pass `--summary` to run all ten cases in-process with `Std.Time.MonotonicNanoseconds` and print median, MAD, min, and max timings via `Std.Diagnostics.Benchmark.SummarizeTimings`.
`math-arithmetic` splits exact arbitrary-precision workloads across 18 cases covering 128, 1,024, and 8,192 bits:
`parse-*` (`BigInt.Parse`), `format-*` (`BigInt.ToDecimal`), `mul-*` (`BigInt.Multiply`), `divrem-*` (`BigInt.DivRem` with `2 * width`-bit dividends), `gcd-*` (`BigInt.Gcd` on coprime and shared-factor pairs), and `frac-*` (`BigFraction.Create` reduction with shared factors followed by `Add` and `Multiply`).
Pass `--summary` to run all 18 cases in-process with `Std.Time.MonotonicNanoseconds` and print median, MAD, min, and max timings via `Std.Diagnostics.Benchmark.SummarizeTimings`.
`game` runs pathfinding across two obstacles, steps a physics body, and prepares 128 sprites per round.
`io` normalizes paths and reads 64-line temporary files through `Streams.ReadLine`.
`system` splits host storage, synchronization, and shared-memory measurements across ten cases:
`map-read-4k` and `pos-read-4k` (4 KiB file via `Std.Io.Fs.Mapping.OpenRead` vs `FileChannel.ReadAt`),
`map-read-4m` and `pos-read-4m` (4 MiB file via `Std.Io.Fs.Mapping.OpenRead` vs `FileChannel.ReadAt`),
`mutex-contend` and `sem-contend` (four workers under `Tasks.Run`),
`barrier-cycle` (cyclic four-party barrier generations),
`waitany-wake` (`Tasks.WaitAny` fast path, wakeup latency, and registration cleanup),
`sync-idle-cpu` (`Mutex.LockWithin` and `Semaphore.AcquireWithin` timeouts with process CPU time from `Benchmarks.Shared.Metrics.ProcessTime`),
and `shm-turn` (single-process `Std.Memory.Shared` 4 KiB turn throughput with explicit unlink and close).
Pass `--summary` to run all ten cases in-process with `Std.Time.MonotonicNanoseconds` and print median, MAD, min, and max timings via `Std.Diagnostics.Benchmark.SummarizeTimings`, plus `cpu_ms` and `wall_ms` for `sync-idle-cpu`.
`testing` splits property-based testing and simulation measurements across six cases:
`prop-gen-int` (signed, unsigned, and boolean draws),
`prop-gen-text` (ASCII and full Unicode string draws),
`prop-shrink` (failure discovery and shrinking on an array-sum property),
`prop-replay-json` (version-1 JSON encode, decode, and replay),
`sim-clock-sched` (virtual timers and deterministic two-action scheduling),
and `sim-files-net` (in-memory file durability, crash restart, and framed paired network delivery).
Pass `--summary` to run all six cases in-process with `Std.Time.MonotonicNanoseconds` and print median, MAD, min, and max timings via `Std.Diagnostics.Benchmark.SummarizeTimings`.
`db-sqlite` splits SQLite measurements across four cases:
`sqlite-open-close` (file-backed open and close in a scoped temporary directory),
`sqlite-prepared-exec` (reused prepared-statement inserts in an in-memory transaction),
`sqlite-tx-batch` (50-row WAL transaction batches on a file-backed database),
and `sqlite-stream-read` (`QueryEach` streaming reads across seeded rows).
Pass `--summary` to run all four cases in-process with `Std.Time.MonotonicNanoseconds` and print median, MAD, min, and max timings via `Std.Diagnostics.Benchmark.SummarizeTimings`.
`gui` maps messages across a nested view tree without opening a window.
The pipe test includes writer startup in elapsed time. Only the reader process records memory use.
It transfers 68 KiB in quick mode and 1 MiB in normal mode. Both sizes require multiple reads.
Windows must allow the writer to connect to the local named pipe.

The text report shows cumulative managed allocation size under `Alloc` and cumulative native allocation size under `Native`.
`Heap peak` shows peak live managed bytes. `RSS peak` shows peak resident process memory.
These measures overlap. Do not add them together.

## Recursive Fibonacci

Two standalone workloads follow the recursive `uint64` calculation in [drujensen/fib](https://github.com/drujensen/fib).
The [FPAS project](../../../../benchmarks/runtime/fib.fpasproj) uses [checked arithmetic](../../../../benchmarks/runtime/fib.fpas).
The [FPASM project](../../../../benchmarks/fpasm/fib.fpasproj) has a [matching caller](../../../../benchmarks/fpasm/fib.fpas) and a [wrapping integer kernel](../../../../benchmarks/fpasm/fib/kernel.fpasm).
Both return `2971215073` for input 47 and `832040` for input 30 in quick mode. Neither input overflows.
The default benchmark groups exclude these programs.

[Partial inlining](../compiler/native-layout.md#partial-inlining) can reduce the number of calls in a release build.
In these kernels, the first recursive call also provides the result for the second call in a register.
The program computes the results at run time. The number of evaluated calls grows linearly with the input.
Elapsed time includes process startup and does not measure the cost of traversing the full recursion tree.
Profiling counts the original calls, so its elapsed time does not measure the optimized path.

### Project and source builds

Build the [runner](#running-benchmarks) first.
Run `.temp-data/benchmarks --only build-inputs --iterations 6 --warmup 1 --no-profile --output .temp-data/build-inputs.json`.
On Windows, start `.\.temp-data\benchmarks.exe`.

The [comparison](../../../../benchmarks/runner/buildinputs.fpas) builds `fib.fpasproj` and its entry file `fib.fpas` with the same SDK and release options.
The runner clears `FPAS_STD_ROOT` and `FPAS_RUNTIME_ROOT` for the compiler process.
Each compiler uses its installed `std.fplib` and [runtime archive](../build/runtime-archive.md).
An explicit `--runtime-root` would build a custom runtime on first use and include that work in the measurement.
Each round uses separate output paths and cache directories for the two inputs.
Odd rounds start each pair with the project. Even rounds start with the source file.

| Row suffix | Cache setting | Expected compiler result |
| --- | --- | --- |
| `-disabled` | `--cache-max-mb 0` with a separate output path | `built` |
| `-empty` | `--cache-max-mb 512` with a fresh cache and output path | `built` |
| `-warm` | Repeat the empty-cache command with its output and cache intact | `reused` |

The runner rejects an unexpected build status or checksum.
Only the compiler invocation contributes to the elapsed time.
The runner checks each executable with `--quick` after timing and expects `checksum=832040`.
It excludes warmup rounds and skips profiling for all six rows.
Use `runMs.median`, `runMs.min` and `runMs.max` in the JSON report to compare build times.

Run `bin/fpas test --filter BuildInputs tests/native/native-tests.fpasproj` to check the comparison.
The [isolation test](../../../../tests/native/benchmarks/buildinputs.fpas) checks for one build receipt in each cache.
The [report test](../../../../tests/native/benchmarks/benchmarks.fpas) checks the median and range against the individual samples.

## Collection values

Run `.temp-data/benchmarks --only values --iterations 5` to reproduce the comparison.
All 18 rows share one executable. Count its build time and size only once.

Each process performs 4,096 rounds (8 with `--quick`) on 256 integer keys with
initial values equal to their keys. Each round starts from the original collection.

- `assign` assigns the collection and reads one value. `copy` takes a full array
  slice or reinserts every dictionary entry into an empty dictionary.
- `once` writes one key. `batch` writes 16 distinct keys in one working version.
  `history` also saves the version before each write and reads the old values back.
  These rows include the cost of storing the snapshots.
- `pages` is a benchmark-only persistent table for dense integer keys. Each update
  replaces the root and one 16-element page, sharing the remaining pages. It
  cannot represent arbitrary dictionary keys.
- The last five rows sum the same moving window of 128 elements using a range,
  a direct slice loop, a materialized slice, a view loop or explicit `View.Get` calls.

Compare `dict-once`, `dict-batch` and `dict-history` to measure the cost of
retaining intermediate versions. A [dictionary snapshot](../compiler/native-compiler.md#runtime-collections)
can share the original entries and index. Check both the number of allocations
and their total size. Many small updates can allocate fewer bytes than a full copy.
Compare peak heap and peak RSS to measure how much memory stays in use during the run.

## Bounded copies

Run `--only io-copy` to copy 1 MiB in 4 KiB blocks. Quick mode copies 32 KiB.
`copy-memory-direct` calls the memory adapters directly. `copy-file-direct` uses `File.ReadChunk` and `File.WriteAll`.
`copy-memory` and `copy-file` use [Readers.Copy](../../std/io/streams/readers.md#copy-with-a-limit).
Each case verifies the output bytes and reports the number of bytes copied.

Build the project in Release mode and run it with `--summary`.
The program excludes setup and verification from its internal copy times.
It alternates case order for five rounds after one warm-up.
Use `copy-file --large --summary` for 10 MiB at the same buffer capacity.

## Transfer callbacks

Run `--only io-transfer` for 1,024 file reads and 1,024 local pipe exchanges per case.
Each read fills the same 64-byte target. The host still allocates a source array per read.
Quick mode uses 64 blocks. A normal case returns checksum 217088.

| Case | Read operation |
| --- | --- |
| `transfer-direct` | Call the concrete reader directly. |
| `transfer-constraint` | Pass a record that implements the generic reader constraint. |
| `transfer-callback` | Pass a synchronous function and the borrowed handle separately. |
| `transfer-checked` | Use [Transfer.Read](../../std/io/streams/transfer.md) with range, deadline, cancellation and result checks. |

Build the project in Release mode and pass `--summary` to its executable to exclude setup and process startup.
The program warms each case once and alternates the order over five measured rounds.
It prints file and pipe times in nanoseconds. The pipe time includes writing each block to the peer.

## Retained snapshots

Use `--only collections-snapshots` to compare `snapshot-tree` (TreeMap) with `snapshot-path` (PersistentMap)
and `snapshot-array` (array) with `snapshot-list` (ArrayList).
Each case starts with 4,095 integers. It changes one value per edit and keeps all 1,025 versions.
The program then checks each changed key before and after the edit. The checksum is 4,717,056.
Quick mode starts with 255 integers and makes 64 edits.

The runner measures the whole process. To measure only the edits, checks and release of the history,
build the project in Release mode and run the executable with a case name followed by `--summary`.
It prints the median and median absolute deviation in nanoseconds for five samples after one warm-up.
Use `--seed` instead to profile construction alone. Subtract its recursive insert count from the full
profile to count the nodes visited during replacement.

To sample the live heap, choose a fresh file prefix `P` in an existing directory.
Set `FPAS_NATIVE_ARC_STRESS=1`, `FPAS_PROFILE_OUTPUT=P.json` and `FPAS_PROFILE_STOP=P.stop`.
Pass `snapshot-path --held P` to the executable. It saves the live profile as `P.live.json`
before the final report replaces `P.json`. Repeat with a new prefix and `--dropped` to keep only
the initial and final versions. Compare `liveHeapBytes`. Run timing tests without these variables.

## JSON report schema

`--report json` writes one UTF-8 JSON document to stdout (`version: 1`,
`format: "fpas-benchmarks"`). `--output FILE` saves the same document without
changing the selected stdout format.

| Field | Meaning |
| --- | --- |
| `version`, `format` | `1` and `"fpas-benchmarks"` |
| `platform`, `compiler` | Target operating system (`windows` or `linux`) and absolute compiler path |
| `quick`, `profiled` | Whether `--quick` was active and whether allocation profiling ran |
| `iterations`, `warmup`, `selfBuildIterations` | Configured iteration counts |
| `cpu` | Requested logical processor index or `null` for inherited affinity |
| `baselineCompiler`, `pairOrder` | Comparison runs add the absolute reference path and `alternating-baseline-first` |
| `benchmarks` | Array of candidate results in execution order |

Each item in `benchmarks` contains `name`, `buildMs`, `buildCpuMs`, `executableBytes`,
`runMs`, `cpuMs`, `profiled`, `allocations`, `allocatedBytes`,
`peakHeapBytes`, `liveHeapBytes`, `peakResidentBytes`, `nativeAllocations`, `nativeAllocatedBytes`,
`nativeFrees`, `liveNativeBytes`, `peakNativeBytes`, `arcCommits`, `arcMs`, `arcRecovered`, `arcReused`, `arcSettles`, `arcSettleMs`, `calls` and `checksum`.
The ARC counters separate shared commits, recovered write permissions, [constructor reuse](benchmark-lifetimes.md#constructor-reuse) and local transfers.
`arcSettleMs` is the part of `arcMs` spent on local transfers.
Both `runMs` and `cpuMs` contain `median`, `mad`, `min`, `max` and `samples` in execution order.
Build and run durations use milliseconds with six fractional digits in JSON and three in text.
For `self-build` and `build-inputs`, the two build times are the corresponding run medians.

Each comparison row adds the matching `baseline` result, `fasterPairs` and `changePercent`.
Sample indices match across both results. Equal times do not count as wins.
A zero baseline median gives `null` for the percentage.

## Runner source

- [Project manifest](../../../../benchmarks/runner/benchmarks.fpasproj)
- [CLI entry point](../../../../benchmarks/runner/runner.fpas)
- [Data model and timing summary](../../../../benchmarks/runner/model.fpas)
- [Profile JSON reader](../../../../benchmarks/runner/profile.fpas)
- [CPU counters and affinity](../../../../benchmarks/runner/cpu.fpas)
- [Child process timings and output checks](../../../../benchmarks/runner/commands.fpas)
- [Measurement driver](../../../../benchmarks/runner/measure.fpas)
- [Text and JSON report formatter](../../../../benchmarks/runner/report.fpas)

## Compiler edit benchmark

The [edit-loop benchmark](../../../../tools/edit-loop-bench/edit-loop-bench.fpasproj) measures one development build with a fixed compiler.
It excludes SDK publication and test execution.
Run these commands from the repository root on Linux.

```sh
bin/fpas build tools/edit-loop-bench/edit-loop-bench.fpasproj .temp-data/edit-loop-bench.exe
.temp-data/edit-loop-bench.exe --runs 3
```

On Windows, use `bin\fpas.exe` and start `.\.temp-data\edit-loop-bench.exe`.
Use `--target fpas` or `--target gui-gallery` to measure one target. The default runs both.
Use `--compiler PATH` to select another compiler.

| Scenario | Input before each timed build |
| --- | --- |
| C0 | Empty project cache |
| W0 | Warm cache, unchanged sources and no output executable |
| W1 | Private edit in a unit with few importers |
| W2 | Private edit in a unit with many importers |
| W3 | New public routine in a unit with few importers |

The [driver](../../../../tools/edit-loop-bench/main.fpas) reports the median and range for each scenario.
Use `--work-dir DIR` to select the parent directory for temporary files. The default is `.temp-data/edit-loop-bench/`.
The [workspace routines](../../../../tools/edit-loop-bench/editloop/workspace.fpas) edit copies in a unique subdirectory for each run.
The [isolation test](../../../../tests/native/benchmarks/editloop.fpas) checks that the driver removes that subdirectory after a copy error and keeps existing sources.
The [event reader](../../../../tools/edit-loop-bench/editloop/jsonl.fpas) reports phase times and reuse counts from a separate run with `--progress=jsonl`.

## Verification

Run the [native benchmark tests](../../../../tests/native/benchmarks/benchmarks.fpas)
with `fpas test`.
The [build order fixture](../../../../tests/native/benchmarks/order.fpas) records each invocation.
It uses different output sizes and allocation profiles to check that each result belongs to the correct compiler.
The quick `binary-reader` and `diagnostics-log-disabled` cases each allow up to 1,024 managed allocations for the entire process.
This includes startup and reporting. The quick cases read 131,072 fields and filter 2,048 log calls, respectively.
The tests also check the quick checksums and the separate event reports for the [lifetime workloads](benchmark-lifetimes.md).

```sh
bin/fpas test --filter Tests.Native.Benchmarks.Benchmarks tests/native/native-tests.fpasproj
```

See [profiling](profiling.md) for hotspot inspection and the
[native backend](../compiler/native-backend.md#scalar-ssa) for compiler optimizations.
