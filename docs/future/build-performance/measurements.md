# Build performance measurements

Record these workloads before and after each phase in the [build performance overhaul](README.md).
Store raw logs and JSONL traces under `.temp-data/`.

## Reference workloads

| Workload | Scope | Files / routines |
| --- | --- | --- |
| `tests/fpas/compiler/hello.fpas` | Minimal standalone program and startup overhead | 1 user file plus `Std.Console` |
| `tools/sdk-docs/generate.fpasproj` | Small multi-unit tool | CLI tool project |
| `apps/gui-gallery/gui-gallery.fpasproj` | Desktop GUI application with CUI `external` calls | 294 units, 10,402 routines |
| `src/fpas/compiler/fpas.fpasproj` | Self-hosted compiler (112,729 lines) | 526 units, 9,914 routines |
| `cmake --build .bootstrap/verify/<host> --config Release --target fpas` | Full compiler and SDK publication loop | Stage 1, runtime archive, `fpas`, `std.units`, `.fpstd`, docs |

## Measurement commands

Run cold and warm development builds into separate output paths so the warm build exercises unit caches and `.fpobj` reuse instead of an executable cache hit:

```sh
bin/fpas build --progress=jsonl --cache-dir .temp-data/perf/cache src/fpas/compiler/fpas.fpasproj .temp-data/perf/fpas-cold 2>.temp-data/perf/fpas-cold.jsonl
bin/fpas build --progress=jsonl --cache-dir .temp-data/perf/cache src/fpas/compiler/fpas.fpasproj .temp-data/perf/fpas-warm 2>.temp-data/perf/fpas-warm.jsonl
```

Collect a sampled CPU, phase, and ARC profile on an uncached build:

```sh
bin/fpas profile self --sample --limit 25 src/fpas/compiler/fpas.fpasproj
```

Compare `native.routine` against `native.routine.reused` and `native.routine.runtime` in the JSONL trace to measure unit-object hit rates.

## Baseline results (Windows x86-64, 2026-12-24)

### End-to-end wall times

| Workload | Cold dev | Warm dev (new output) | Warm no-op | Release |
| --- | ---: | ---: | ---: | ---: |
| `hello.fpas` | 277 ms | 250 ms | 19 ms | — |
| `tools/sdk-docs/generate.fpasproj` | 413 ms | 366 ms | — | 455 ms |
| `apps/gui-gallery/gui-gallery.fpasproj` | 22,781 ms | 15,578 ms to 16,113 ms | — | — |
| `src/fpas/compiler/fpas.fpasproj` | 26,322 ms | 16,094 ms to 18,560 ms | — | — |

### Cold dev self-profile (`fpas.fpasproj`, 25,867 ms wall)

| Metric | Value |
| --- | --- |
| Active time | 21,877 ms |
| ARC time | 3,869 ms (15.0 percent of wall time; 887 commits, 6,354 settles, 0 reused) |
| Host I/O time | 134 ms (3,026 fs calls) |
| Managed allocations | 4,677 MB across 35,541,080 allocations (peak live 478 MB, peak RSS 546 MB) |
| Native allocations | 558 MB across 1,132,842 allocations |
| Tasks used | 0 |

| Compiler phase | Time | Share |
| --- | ---: | ---: |
| `parsing` | 2,587 ms | 10.0 percent |
| `semantics` | 7,771 ms | 30.0 percent |
| `loweringSsa` | 6,100 ms | 23.6 percent |
| `optimization` | 1,060 ms | 4.1 percent |
| `codegen` | 7,019 ms | 27.1 percent |
| `linking` | 38 ms | 0.1 percent |

Top self-time routines in the sampled profile:
`RegAlloc.Allocate` (435 ms self / 1,026 ms inclusive),
`Scanner.Tokens.Read` (319 ms / 498 ms),
`Ownership.Planner.Instruction` (293 ms / 735 ms),
`Archive.BuildRoutines` (278 ms / 285 ms),
`Semantic.Expressions.Visit` (274 ms / 2,240 ms),
`LinkedHashMap` `array.createfilled` (264 ms),
`ArrayList.Append` (254 ms),
`Semantic.Rules.Walk` (254 ms / 953 ms),
`Ssa.Build.Construct` (245 ms / 1,039 ms),
`Ssa.Scratch.GetIdx` (221 ms),
`Ownership.Check.Operation` (217 ms / 557 ms),
`Effects.Sites.Walk` (210 ms / 306 ms),
and `VectorLoop.Analyze` (94 ms self in a dev build).

### Warm dev JSONL breakdown (100 percent unit-cache hit)

| Stage | `fpas.fpasproj` (16,094 ms) | `gui-gallery` (15,578 ms) |
| --- | ---: | ---: |
| Startup, manifests, and runtime archive decode | 235 ms | 93 ms |
| Read files, hash, parse headers, decode syntax (`read`) | 2,062 ms | 813 ms |
| `RegisterInterfaces` and `BuildRegistry` | 313 ms | 187 ms |
| Deserialize cached semantic bodies (`reuse`) | 4,344 ms | 1,141 ms |
| Whole-program `flow` and `effects` | 718 ms | 1,000 ms |
| Lower declarations and drain deferred bodies (`lower` + `finish`) | 4,641 ms | 8,359 ms |
| `ModuleVerify`, `Prepare`, `Optimize`, and `Exclusive` | 1,000 ms | 953 ms |
| x86-64 codegen (`native.routine`) | 2,609 ms | 2,907 ms |
| PE32+ linking, digest check, and file write | 172 ms | 125 ms |

| Unit-object reuse counters | `fpas.fpasproj` | `gui-gallery` |
| --- | ---: | ---: |
| Total emitted routines (`native.routine`) | 9,914 | 10,402 |
| Runtime archive routines (`native.routine.runtime`) | 1,251 | 1,673 |
| Non-runtime routines | 8,663 | 8,729 |
| Non-runtime routines reused from `.fpobj` / `.fpstd` | 3,981 (**46.0 percent**) | 2,125 (**24.3 percent**) |
| Non-runtime routines recompiled from scratch | 4,682 (**54.0 percent**) | 6,604 (**75.7 percent**) |

### Bootstrap rebuild breakdown (`.bootstrap/verify/windows/runtime/Release`)

Observed timestamps from a full compiler rebuild with Visual Studio generator:

| Step | Duration |
| --- | ---: |
| `fpas-bootstrap` builds `stage1.exe` | Roughly 10 s to 20 s |
| `stage1.exe --runtime` builds `windows-x86_64.fpar` | Roughly 9 s |
| Unoptimized `stage1.exe` builds `fpas.exe` with `Optimize := true` and no cache | Roughly 47 s |
| `cmake/bootstrap.cmake` rebuilds `std.index`, `std.units`, `windows-x86_64.fpstd`, `generate-sdk-docs`, and docs | Roughly 34 s |

Published SDK artifact sizes on disk: `fpas.exe` 17.62 MB, `std.units` 12.43 MB, `windows-x86_64.fpstd` 4.28 MB, `windows-x86_64.fpar` 0.92 MB, `std.index` 0.03 MB.
