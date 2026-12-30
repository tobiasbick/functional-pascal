# Benchmark

Use `Std.Diagnostics.Benchmark` to run paired microbenchmarks and record repeatable measurements.
The unit separates fixture setup, warmup, measured work, checksum verification, and reporting.
It does not depend on the compiler profiler or on `Std.Diagnostics.Log`.

## Source

- Public unit: [`src/fpas/std/diagnostics/benchmark.fpas`](../../../../src/fpas/std/diagnostics/benchmark.fpas)
- Private statistics unit: [`src/fpas/std/diagnostics/benchmark/stats.fpas`](../../../../src/fpas/std/diagnostics/benchmark/stats.fpas)
- Tests: [`tests/fpas/std/diagnostics/benchmark.fpas`](../../../../tests/fpas/std/diagnostics/benchmark.fpas)

## Types

| Type | Purpose |
| --- | --- |
| `PairOrder` | Execution order for one pair: `BaselineFirst` or `CandidateFirst`. |
| `MemoryCounter` | Peak memory reading: `Unavailable` or `Measured(Bytes)`. |
| `BenchmarkError` | Failure from invalid config, clock errors, or invalid reports. |
| `TimingSummary` | Median, MAD, min, max, representative index and raw `uint64` nanosecond samples. |
| `BenchConfig` | Calibration thresholds, time budget, warmup count, sample count, and optional checksum. |
| `Observation` | Raw record for one measured pair, including order, timings, checksums, and validity. |
| `Distribution` | Per-operation timing distribution in nanoseconds per iteration. |
| `RatioSummary` | Paired ratios defined as candidate elapsed time divided by baseline elapsed time. |
| `PairSummary` | Baseline distribution, candidate distribution, ratio summary, and invalid pair count. |
| `PairReport` | Versioned report (`Version = 1`, `Format = 'fpas-diagnostics-benchmark'`). |

## Operations

- `SummarizeTimings(Samples)` computes median, MAD, minimum, and maximum from a nonempty `uint64` sample array.
  `RepresentativeIndex` identifies the upper middle sample in the original array. Equal values retain their input order.
  For an even count, `MedianNs` is the integer midpoint of the two middle values. The representative sample can differ from this midpoint.
- `SummarizeObservations(Observations)` computes per-operation distributions and paired ratios from raw observations.
  It excludes invalid pairs and pairs with `Iterations <= 0`.
  It excludes valid pairs with `BaselineNs = 0` from ratio statistics and sets `ExcludedReason`.
- `Recompute(Report)` returns a copy of `Report` with `Summary` recomputed from `Report.Observations`.
- `CalibrateWithClock(Prepare, Work, Config, Clock)` doubles iterations from `1` until sample time reaches `MinSampleNs`, total calibration time reaches `TimeBudgetNs`, or count reaches `MaxIterations`.
- `Calibrate(Prepare, Work, Config)` calls `CalibrateWithClock` with `Std.Time.MonotonicNanoseconds`.
- `CompareWithClock(Name, Prepare, Baseline, Candidate, Config, Clock)` calibrates with `Baseline` and measures up to `Samples` alternating pairs.
  Calibration, setup, warmup and measurement share one `TimeBudgetNs` budget.
  The runner calls `Prepare()` for each member and checks its checksum outside the timed interval.
  It checks the budget before each warmup or measured pair. It finishes a started pair even if the budget expires.
  The report gives the completed warmup count in `WarmupPairs`. If no time remains for measurement, `Observations` is empty.
- `Compare(Name, Prepare, Baseline, Candidate, Config)` calls `CompareWithClock` with `Std.Time.MonotonicNanoseconds`.
- `ToJson(Report)` encodes a versioned JSON object with `ratioDefinition: "candidate_divided_by_baseline"` and raw observations.
  It returns `BenchmarkError.InvalidReport` when a float is non-finite or JSON encoding fails.
- `FromJson(Data)` parses a saved report, checks `version`, `format`, `ratioDefinition`, and `memoryPeak`, and recomputes `Summary` from raw observations.

## JSON format

- `memoryPeak` is `{"status":"unavailable"}` or `{"status":"measured","bytes":<uint64>}`.
- `order` in each observation is `"baseline_first"` or `"candidate_first"`.
- `invalidReason` and `excludedReason` are strings or `null`.
- Ratios always represent candidate time divided by baseline time.
- When no valid pair has a nonzero baseline time, `medianRatio`, `minRatio`, and `maxRatio` are `null`.

## Limitations

- `Compare` and `CompareWithClock` always record `MemoryPeak` as `MemoryCounter.Unavailable`.
- `FromJson` ignores any saved `summary` object and derives `Summary` exclusively from `observations`.
