# Native profiler implementation

When `FPAS_PROFILE_OUTPUT` contains a path, the FPAS runtime copies the path
and removes the variable from the process environment. A zero state address
keeps profiling inactive. The runtime keeps the counters in raw memory outside
the managed heap.

The profiler reads the operating system monotonic clock. It charges elapsed
time to the active routine and the last source point on its shadow stack.
Routine depth counts recursive entries once for inclusive time.
The profiler keeps each caller active until its release routines finish,
both on return and when a failure unwinds the stack. For a task
switch, the profiler pauses the outgoing execution and resumes the incoming
execution. An execution that is joining a task retains its inclusive time.
The ARC timer covers shared commits and local transfers.
`arcSettleNs` records the local part of `arcNs`. Inline operations contribute to routine time.
The publication and release counters include direct constructors and direct final drops.
Host timing covers each synchronous slice of a logical host operation.

In independent task scopes, one thread at a time runs FPAS code under the
profiler. A thread leaves the gate while it waits inside a native C call.
Other threads can run FPAS and record their routines while the call
waits. Independent C waits count toward wall time. FPAS active time excludes
those waits.

The profiler uses separate tables for routines, lines and caller-callee pairs.
Each table grows from 256 to 16,777,216 slots. A routine keeps the most frequent caller.
The edge table counts each distinct pair and records failed insertions in `droppedEdges`.

When `FPAS_PROFILE_SAMPLE` has a nonempty value, the runtime skips 32 to 98 events between stack samples.
Host calls and task switches also settle timing. Each sample charges the elapsed interval to the active frame.
It adds inclusive time once per distinct routine on the stack.
The profiler excludes ARC commits from sampled execution time.
Each commit adds the number of objects that published fields and the number of objects that the runtime freed.

When profiling is active, an 8 KiB cache stores 256 source locations.
Each lookup checks the routine metadata address and the code offset or instruction index.
The cache stores file paths and line numbers. Counter tables can move when they grow.

On process exit, the runtime writes a UTF-8 JSON report and releases the
profile state. Windows opens the report path as UTF-16. The
[profile command](profiling.md) reads the report and ranks its counters.
The [report reader](../../../src/fpas/compiler/compiler/cli/run/profilereport.fpas)
resolves each distinct source path once per report. It uses a stable merge sort
for routine and line rankings.

## Source

- [Profiler lifecycle and attribution](../../../src/fpas/runtime/native/runtime/profile.fpas)
- [Frame entry, return and cleanup](../../../src/fpas/runtime/native/runtime/frames.fpas)
- [Additional counters and sampling](../../../src/fpas/runtime/native/runtime/profile/metrics.fpas)
- [Counter tables](../../../src/fpas/runtime/native/runtime/profile/table.fpas)
- [JSON report](../../../src/fpas/runtime/native/runtime/profile/report.fpas)
- [Monotonic clock](../../../src/fpas/runtime/native/runtime/monotonicclock.fpas)
- [Report file](../../../src/fpas/runtime/native/runtime/profile/platform.fpas)
- [Environment flag and path reader](../../../src/fpas/runtime/native/runtime/environment.fpas)
- [JSON string encoding](../../../src/fpas/runtime/native/runtime/json.fpas)
- [Shared source point lookup](../../../src/fpas/runtime/native/runtime/framelocation.fpas)
- [Layout constants](../../../src/fpas/compiler/compiler/source/target/layout.fpas)
- [Process profiler cell](../../../src/fpas/runtime/native/runtime/state.fpas)
- [Native profile tests](../../../tests/native/profile/profile.fpas)
- [Release timing on return and failure](../../../tests/native/profile/cleanup.fpas)
- [C union update allocation test](../../../tests/native/profile/union_updates.fpas)
- [Independent scope profile test](../../../tests/native/ffi/foreign.fpas)
