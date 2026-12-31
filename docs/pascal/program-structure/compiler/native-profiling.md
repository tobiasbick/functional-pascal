# Native profiler implementation

When `FPAS_PROFILE_OUTPUT` contains a path, the FPAS runtime copies the path
and removes the variable from the process environment. A zero state address
keeps profiling inactive. The runtime keeps the counters and tables in raw memory
allocated through `malloc` and `free` outside the managed heap and the measured native allocator.

The profiler reads the operating system monotonic clock.
It charges elapsed active time to the active routine and the last source point on its shadow stack.
Routine depth counts recursive entries once for inclusive time.
The profiler keeps each caller active until its release routines finish, both on return and when a failure unwinds the stack.
For a task switch, the profiler pauses the outgoing execution and resumes the incoming execution.
An execution that is joining a task retains its inclusive time.

The ARC timer covers shared commits and local transfers.
`arcSettleNs` records the local part of `arcNs`.
`EndCommit` sets `ProfileLast` to the end timestamp so sampled runs exclude the commit pause from active time.
The publication and release counters include direct constructors and direct final drops under the profiler guard.
Host timing covers each synchronous slice of a logical host operation and excludes that duration from `activeNs`.
Host calls and elapsed nanoseconds are also recorded per category (`fs`, `console`, `process`, `network`, `pipe`, `other`) and per routine.
Raw and C allocations track live pointers in a tombstone hash table so `nativeFrees`, `liveNativeBytes`, and `peakNativeBytes` report exact tracked counts.
The runtime updates the live pointer table and the active routine counters under one lock in both modes.

In independent task scopes, one thread at a time runs FPAS code under the profiler.
Thread-local allocation fast paths (`LocalPages`) stay enabled while profiling is active, and each fast-path allocation reports directly to `Profile.Allocate` under the serial gate.
A thread leaves the gate while it waits inside a native C call.
Other threads can run FPAS and record their routines while the call waits.
Independent C waits count toward wall time. FPAS active time excludes those waits.

The profiler uses separate open-addressing tables for routines, lines, caller-callee pairs, live native pointers, and call stacks.
The routine, line, and edge tables grow from 256 to 16,777,216 slots with overflow checks before allocation.
The native live-pointer table grows from 256 to 1,048,576 slots.
The call-stack table captures up to 24 frames per stack and grows from 64 to 65,536 slots.
Failed insertions increment `droppedRoutines`, `droppedLines`, `droppedEdges`, or `droppedStacks`.

When `FPAS_PROFILE_SAMPLE` has a nonempty value, the runtime skips 1,024 to 2,044 runtime events between cooperative stack samples and also starts a 10 ms background OS timer sampler.
On Windows, the timer thread briefly suspends the main thread, reads `RIP` and the shadow frame chain when no profiler update is active, and immediately resumes before recording the sample.
On Linux, the timer thread sends `SIGPROF` to the main thread only after the runtime installs its signal action.
The signal handler records `RIP` and the shadow frame chain in a mailbox for the timer thread.
If the operating system cannot prepare timer sampling, cooperative sampling and the timeout watcher can still run.
Because the timer sampler inspects the running thread even without calls or allocations, tight CPU loops record both routine and line samples.
Host calls and task switches also settle timing.
A skipped allocation event still updates the routine and line counters. It does not read the clock or walk the stack.
Each sample charges the elapsed interval to the active frame and increments per-routine and per-line `samples`.
It adds inclusive time once per distinct routine on the stack.
The profiler excludes ARC commits and host slices from sampled active time.
Both modes count each local ARC transfer and measure its duration.
When a source frame is available, the runtime records the transfer in its routine and on the source line that triggered it.
Raw rows omit `arcSettles` and `arcSettleNs` when the count is zero.
The command reports zero for these rows.

When `FPAS_PROFILE_STOP` is set (used by `fpas profile run --timeout-ms`), the background watcher polls for that marker file every 10 ms.
When the marker appears, the watcher takes a final sample in sample mode, writes an atomic snapshot with `.tmp` replacement under the profiler mutex, and creates a `.snap` completion file.
`Profile.Start` opens the profiler mutex in all profiling modes.
That mutex protects table growth, table disposal, native allocation tracking, counter updates, timer sampling, and snapshot serialization.
Suspended thread captures do not acquire the mutex.

When profiling is active, an 8 KiB cache stores 256 source locations.
Each lookup checks the routine metadata address and the code offset or instruction index.
On x86-64, the frame-pointer walk (`FindCodeDelta`) inspects at most 1024 frames and 16 MiB of stack distance.
If a frame exceeds that limit or lacks a frame pointer, lookup returns offset zero.

On process exit, the runtime guards against duplicate shutdown calls, writes a UTF-8 JSON report, and releases all profiler tables.
If serialization runs out of memory or opening, writing, or closing the report file fails, the runtime writes a diagnostic to standard error.
Windows opens the report path as UTF-16. Linux writes the full buffer with a loop and checks `fclose`.
The [profile command](../cli/profiling.md) reads the report and ranks its counters.
The [report reader](../../../../src/fpas/compiler/compiler/cli/run/profile/reader.fpas) resolves each distinct source path once per report and uses a stable merge sort.

## Source

- [Profiler lifecycle and attribution](../../../../src/fpas/runtime/native/runtime/profile.fpas)
- [Frame entry, return and cleanup](../../../../src/fpas/runtime/native/runtime/frames.fpas)
- [Additional counters, host categories, native tracking, and sampling](../../../../src/fpas/runtime/native/runtime/profile/metrics.fpas)
- [Counter tables](../../../../src/fpas/runtime/native/runtime/profile/table.fpas)
- [Call-stack capture table](../../../../src/fpas/runtime/native/runtime/profile/stacks.fpas)
- [Timer sampler and timeout snapshot watcher](../../../../src/fpas/runtime/native/runtime/profile/sampler.fpas)
- [JSON report](../../../../src/fpas/runtime/native/runtime/profile/report.fpas)
- [Monotonic clock](../../../../src/fpas/runtime/native/runtime/monotonicclock.fpas)
- [Report file](../../../../src/fpas/runtime/native/runtime/profile/platform.fpas)
- [Environment flag and path reader](../../../../src/fpas/runtime/native/runtime/environment.fpas)
- [JSON string encoding](../../../../src/fpas/runtime/native/runtime/json.fpas)
- [Shared source point lookup](../../../../src/fpas/runtime/native/runtime/framelocation.fpas)
- [Layout constants](../../../../src/fpas/compiler/compiler/source/target/layout.fpas)
- [Process profiler cell](../../../../src/fpas/runtime/native/runtime/state.fpas)
- [Native profile tests](../../../../tests/native/profile/profile.fpas)
- [Snapshot watcher after timer setup failure](../../../../tests/native/profile/sampler.fpas)
- [Release timing on return and failure](../../../../tests/native/profile/cleanup.fpas)
- [C union update allocation test](../../../../tests/native/profile/union_updates.fpas)
- [Independent scope profile test](../../../../tests/native/ffi/foreign.fpas)
