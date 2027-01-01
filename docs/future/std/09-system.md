# Phase 9. Host services and diagnostics

Build portable observations and configuration on [text](04-text.md), [formats](05-serialization.md) and [network services](06-network.md).
Keep process inspection separate from application policy and telemetry export.

## 9.1. Describe the host

Start with [process information](../../pascal/std/process.md) and the reserved homes in the [namespace policy](../../specs/std-namespaces.md).

| Area | Proposed public behavior | Edge cases |
| --- | --- | --- |
| `Std.Process.Hardware` | Report architecture, available processors, memory and supported observations with units and sample time | Missing counters, affinity restrictions and host totals that differ from process limits |
| Resource usage | Separate cumulative process CPU time, resident memory and system load. Compute rates from two monotonic samples. | Counter reset, zero elapsed time, unavailable metric and integer overflow |
| `Std.Process.Users` | Resolve the active account and group memberships. Make wider enumeration an explicit bounded request. | Unknown identifier, refused access, large result and partial enumeration |
| Service lifecycle | Report startup, ready, stop requested and stopped states. Connect host events to [signals](../../pascal/std/process/signals.md) and task cancellation. | Duplicate stop, startup failure, shutdown timeout and missing service manager |

Return an unavailable value or an expected error for missing information. Do not report a fabricated zero.
Keep platform-specific operations behind a separate adapter. Exclude account changes and service installation from ordinary inspection.

## 9.2. Resolve typed configuration

1. Define a field specification with a key, expected type, default, validation rule and sensitivity flag.
   Reuse [command-line declarations](../../pascal/std/process/commandline.md) and [environment snapshots](../../pascal/std/process/environmentvariables.md).
2. Apply defaults, files, environment values and explicit command-line arguments in that order. Later sources take precedence.
   Keep the source location for each winning value. Distinguish an omitted value, an empty string and an explicit reset.
3. Decode JSON, TOML and the supported YAML profile through existing readers.
   Specify replacement rules for arrays and nested records. Report key collisions before conversion.
4. Validate a complete candidate before publishing an immutable snapshot.
   On reload failure, retain the previous snapshot and report field paths without sensitive values.
   Use the [filesystem watcher](../../pascal/std/io/fs/watch.md) to detect replacement and rescan after overflow.

## 9.3. Add metrics and telemetry export

- Add a caller-owned `Std.Diagnostics.Metrics` registry with counters, gauges and histograms.
  Define names, units, bucket edges and permitted label keys at registration.
- Reject incompatible registrations. Bound the total series count and label lengths.
  Report dropped observations separately. Avoid account identifiers and arbitrary request text in labels.
- Take consistent snapshots under concurrent updates. Keep the clock injectable.
  Test bucket boundaries, overflow, aggregation and a snapshot during shutdown.
- Connect [logs](../../pascal/std/diagnostics/log.md) and [traces](../../pascal/std/diagnostics/trace.md) through existing context identifiers.
  Start with a local text metrics endpoint. Follow with a documented OpenTelemetry export profile.
- Bound exporter batches, retries, queue size and shutdown time. Avoid recursive logging when the exporter fails.
  Keep remote delivery opt-in and separate from measurement.

## Acceptance

- Use synthetic host snapshots to compare unit conversions and missing-field behavior on both targets.
  Exercise service startup and shutdown with a simulated manager and record native checks separately.
- Test every pair of configuration sources, invalid reloads, file replacement and redaction in errors and traces.
- Compare metric snapshots with an independent consumer. Stall the exporter and verify bounded queues and continued application progress.
- Measure idle CPU usage, updates per second, snapshot latency and maximum memory at the configured series limit.

[Roadmap](README.md) · [Verification](verification.md)
