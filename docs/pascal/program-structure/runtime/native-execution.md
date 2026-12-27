# Native execution services

Stage 1 and published executables use FPAS for host imports and task scheduling.
See the [native compiler](../compiler/native-compiler.md).

## Native host imports

The FPAS dispatcher turns verified import arguments into an adapter request.
It copies contiguous guest byte spans and writes string spans without copying their text.
A process start request also contains spans for arguments and environment entries.

FPAS reads the clocks, the environment, and standard stream terminal information through OS imports.
The wall clock supplies Unix nanoseconds. The monotonic clock supplies milliseconds or nanoseconds.
The [clock test](../../../../tests/native/runtime/clock_storage.fpas) checks that each clock writes only one result word.
Windows uses dynamic time zone rules to return active and candidate offsets.
FPAS writes console text through OS imports and converts interactive Windows output to UTF-16.
The FPAS session validates requests and replies, writes binary standard output and error through the dispatcher, and owns the resource table and worker pool.
The adapter dispatches filesystem, pipe, interactive terminal, and [child process operations](native-child-processes.md).
Read-only local imports (clocks, environment, terminal info, error codes, digests, and random bytes) run without pausing CPU workers.
The dispatcher validates string-array arguments before allocating request buffers and can suspend a task while an I/O worker runs a request.
It starts work in a free slot, polls for completion, cancels pending requests when allowed, and frees request buffers before propagating cancellation.
An acquisition already in progress completes so that the resulting owner can release its resource.

The dispatcher converts replies into guest values, including file metadata, name lists, and child process events.
The call record stores a 144-byte reply and a 288-byte work area.
The work area holds one reply buffer and 144 bytes of native scratch.
It roots intermediate references while allocating a result.
Successful acquisitions produce a release obligation in the current frame.
I/O errors retain both the portable tag and the native error code.
See the [platform adapter](runtime-support.md) for native I/O operations.

| Source | Responsibility |
| --- | --- |
| [host.fpas](../../../../src/fpas/runtime/native/runtime/host.fpas) | Host dispatch and asynchronous request control |
| [host/adapter.fpas](../../../../src/fpas/runtime/native/runtime/host/adapter.fpas) | Open and close the process host session and run synchronous requests |
| [host/operations.fpas](../../../../src/fpas/runtime/native/runtime/host/operations.fpas) | Dispatch filesystem, channel, terminal, and child process requests |
| [host/local.fpas](../../../../src/fpas/runtime/native/runtime/host/local.fpas) | Implement local clock, terminal, environment, digest, and error-code requests |
| [host/handlers.fpas](../../../../src/fpas/runtime/native/runtime/host/handlers.fpas) | Register and invoke the selected worker and release handlers |
| [host/requests.fpas](../../../../src/fpas/runtime/native/runtime/host/requests.fpas) | Guest argument conversion and request buffers |
| [host/replies.fpas](../../../../src/fpas/runtime/native/runtime/host/replies.fpas) | Result conversion, roots, and ownership |
| [host/validation.fpas](../../../../src/fpas/runtime/native/runtime/host/validation.fpas) | Request spans and reply formats |
| [host/bytes.fpas](../../../../src/fpas/runtime/native/runtime/host/bytes.fpas) | Packed byte transfers |
| [host/environment.fpas](../../../../src/fpas/runtime/native/runtime/host/environment.fpas) | UTF-8 environment lookup and error reporting |
| [host/platform.fpas](../../../../src/fpas/runtime/native/runtime/host/platform.fpas) | Linux and Windows clocks and terminal flags |
| [host/zone.fpas](../../../../src/fpas/runtime/native/runtime/host/zone.fpas) | Read Windows system time-zone offsets |
| [monotonicclock.fpas](../../../../src/fpas/runtime/native/runtime/monotonicclock.fpas) | Shared nanosecond clock for the host import and profiler |
| [output.fpas](../../../../src/fpas/runtime/native/runtime/output.fpas) | Standard stream text, binary, and diagnostic output |
| [FPAS runtime entry points](runtime-abi.md) | Host calls, resource release, and task call storage |
| [host/diagnostics.fpas](../../../../src/fpas/runtime/native/runtime/host/diagnostics.fpas) | Failure messages with host import names |
| [host.h](../../../../src/bootstrap/runtime/host.h) | Request, reply, and root storage |
| [host_layout.h](../../../../src/bootstrap/runtime/host_layout.h) | Host protocol checks |

## I/O lifetime

1. A read borrows the owner's slot. The dispatcher keeps the request and its buffer alive across task suspension.
2. A timed wait uses one monotonic deadline. A retry or unrelated wakeup cannot extend it.
3. If a socket read would block, the runtime registers with `epoll` on Linux or Winsock on Windows.
   The [event loop](native-tcp.md#event-loop) wakes the owner to check readiness and retry the transfer.
4. On completion, timeout or cancellation, the owner removes the registration. Windows also drains socket callbacks.
   A pending Windows pipe request retains its buffer until the completion port returns its packet, even after `CancelIoEx`.
5. The dispatcher releases the borrow before the task resumes or unwinds. It publishes the result once or discards it on cancellation.
   Only the owner releases the resource. Cancellation cannot reverse an OS transfer.

See [I/O workers](#native-io-workers) for blocking calls and detached DNS requests.

## Native I/O workers

TCP sockets, UDP sockets, and local pipes wait in the [event loop](native-tcp.md#event-loop).

The dispatcher reuses idle workers and starts another worker when all slots are occupied.
After admission, the dispatcher copies borrowed text and moves the native write buffer to the worker.
Workers release the pool lock during blocking I/O and publish replies under the lock.
Completion wakes the dispatcher. The result occupies its slot until collection or cancellation.
When the dispatcher frees a slot, it wakes [tasks waiting for file admission](../../../../tests/native/io/workeradmission.fpas).
Directory watches and file requests can make progress concurrently.

On cancellation the dispatcher stops waiting for a [system lookup](native-tcp.md#system-resolver).
For other operations it waits for the worker to finish. It releases
an acquired resource if the caller cannot receive it. A release request
runs even when cancellation arrives before it starts. Pool shutdown joins
started workers before it frees their synchronization state.

Linux uses pthreads. Only the main thread receives [termination requests](native-process.md#termination-requests).
Windows uses CRT threads and Win32 condition variables.
Workers check an [atomic cancellation word](../compiler/atomics.md#raw-memory) with an acquire load for each directory entry.
The dispatcher publishes 1 for cancellation or 2 for an abandoned DNS lookup.
The pool lock protects phases, admission, replies and reuse. Reset the word separately before reuse.

| Source | Responsibility |
| --- | --- |
| [host/workers.fpas](../../../../src/fpas/runtime/native/runtime/host/workers.fpas) | Admission, reply collection, the idle completion wait, cancellation, and worker shutdown |
| [host/workers/snapshot.fpas](../../../../src/fpas/runtime/native/runtime/host/workers/snapshot.fpas) | Owned request spans and argument tables |
| [host/workers/cancellation.fpas](../../../../src/fpas/runtime/native/runtime/host/workers/cancellation.fpas) | Read the worker cancellation state |
| [host/synchronization.fpas](../../../../src/fpas/runtime/native/runtime/host/synchronization.fpas) | Thread startup, join, mutexes, and bounded or unbounded condition waits |

The [concurrent host I/O fixture](../../../../tests/fpas/runtime/task-io.fpas)
checks cancellation of a pending watch, temporary entry cleanup, lock release,
and file slot reuse.
The [directory watch pool fixture](../../../../tests/fpas/std/io/fs/watch_pool.fpas)
checks that file writes can progress while multiple directory watches wait.

## Native filesystem

FPAS uses libc on Linux and kernel32 on Windows for file I/O and metadata.
Whole-file reads, writes and digests operate on regular files.
The initial read buffer uses the file size at open, up to 64 MiB.
FPAS reads until EOF even if the size changes or the file reports a size of zero.
Metadata operations let the caller decide whether to follow the final link.
Temporary entries use the same path and metadata routines as other files.
Reads, digests and directory listings check for worker cancellation between blocks or entries.
Workers close handles on success and failure and transfer result buffers to the host session.

| Source | Responsibility |
| --- | --- |
| [host/filesystem.fpas](../../../../src/fpas/runtime/native/runtime/host/filesystem.fpas) | Apply filesystem requests to paths and resources |
| [host/filesystem/contents.fpas](../../../../src/fpas/runtime/native/runtime/host/filesystem/contents.fpas) | Read and hash file contents |
| [filesystem/platform.fpas](../../../../src/fpas/runtime/native/runtime/host/filesystem/platform.fpas) | Open, read, write, and close native file handles |
| [filesystem/metadata.fpas](../../../../src/fpas/runtime/native/runtime/host/filesystem/metadata.fpas) | Get and set path metadata |
| [filesystem/linux/attributes.fpas](../../../../src/fpas/runtime/native/runtime/host/filesystem/linux/attributes.fpas) | Update timestamps and permissions on open Linux files |
| [filesystem/linux/currentpath.fpas](../../../../src/fpas/runtime/native/runtime/host/filesystem/linux/currentpath.fpas) | Join relative paths to the Linux working directory |
| [filesystem/linux/stat.fpas](../../../../src/fpas/runtime/native/runtime/host/filesystem/linux/stat.fpas) | Bind Linux stat calls and read the glibc x86-64 stat layout |
| [filesystem/paths.fpas](../../../../src/fpas/runtime/native/runtime/host/filesystem/paths.fpas) | Convert and resolve native paths |
| [filesystem/links.fpas](../../../../src/fpas/runtime/native/runtime/host/filesystem/links.fpas) | Create links and read stored link targets |
| [filesystem/directories.fpas](../../../../src/fpas/runtime/native/runtime/host/filesystem/directories.fpas) | Create directories and collect immediate entry names |
| [filesystem/faults.fpas](../../../../src/fpas/runtime/native/runtime/host/filesystem/faults.fpas) | Map system errors and preserve their codes |

### Native filesystem mutations

FPAS writes atomic creates, replacements, and copies to sibling stages.
It closes the handle and attempts to remove a failed stage.
The reply keeps the original I/O error.
File replacement preserves access permissions. Durable publication syncs
the stage and the filesystem metadata that the platform exposes.
Copies and recursive removals check worker cancellation during traversal.
Recursive removal unlinks final symbolic links and name-surrogate reparse points as entries.

The temporary entry owns its identity and native file reader through
publication and cleanup. For a durable replacement, FPAS marks the rename
as complete before checking the final sync. If the sync fails after the
rename succeeds, the entry keeps its new path.

| Source | Responsibility |
| --- | --- |
| [mutations/posixpublication.fpas](../../../../src/fpas/runtime/native/runtime/host/filesystem/mutations/posixpublication.fpas) | Stage and publish files on Linux |
| [mutations/windowspublication.fpas](../../../../src/fpas/runtime/native/runtime/host/filesystem/mutations/windowspublication.fpas) | Stage and publish files on Windows |
| [mutations/posixentries.fpas](../../../../src/fpas/runtime/native/runtime/host/filesystem/mutations/posixentries.fpas) | Move entries and remove trees on Linux |
| [mutations/windowsentries.fpas](../../../../src/fpas/runtime/native/runtime/host/filesystem/mutations/windowsentries.fpas) | Move entries and remove trees on Windows |
| [mutations/posixpermissions.fpas](../../../../src/fpas/runtime/native/runtime/host/filesystem/mutations/posixpermissions.fpas) | Copy Linux permissions and ACLs |
| [mutations/windowspermissions.fpas](../../../../src/fpas/runtime/native/runtime/host/filesystem/mutations/windowspermissions.fpas) | Copy Windows DACLs |
| [mutations/posixapi.fpas](../../../../src/fpas/runtime/native/runtime/host/filesystem/mutations/posixapi.fpas) | Linux descriptors, rename, and sync |
| [mutations/windowsapi.fpas](../../../../src/fpas/runtime/native/runtime/host/filesystem/mutations/windowsapi.fpas) | Windows handles, rename, disposition, and flush |

### Native file handles

[Positional file access](../../std/io/fs/file.md#positional-access) uses `pread` and `pwrite` on Linux.
On Windows, the first share opens an overlapped handle with `ReOpenFile`.
Each request has its own event and 64-bit offset. The worker drains completion before releasing the buffer.
The owner closes both handles after all borrowers finish.

The resource slot counts concurrent positional transfers separately from exclusive cursor operations.
The shared worker pool admits up to 32 regular file requests at once. Pipe endpoints use separate admission.
Additional tasks park before reserving a worker. Cancellation discards the result after the OS call returns.

File writes transfer their native byte buffer to the worker without a second copy.
Rooted opens check each component and reject symbolic links and name-surrogate reparse points.
Directory cursors keep streams open between calls. A recursive cursor can skip the last subtree.
Temporary entries keep an open handle and capture its identity for publication and cleanup.

| Source | Responsibility |
| --- | --- |
| [handles.fpas](../../../../src/fpas/runtime/native/runtime/host/filesystem/handles.fpas) | Route borrowed file operations and transfer owned results |
| [handles/posix.fpas](../../../../src/fpas/runtime/native/runtime/host/filesystem/handles/posix.fpas), [handles/windows.fpas](../../../../src/fpas/runtime/native/runtime/host/filesystem/handles/windows.fpas) | Perform file operations and release handles on each platform |
| [handles/root.fpas](../../../../src/fpas/runtime/native/runtime/host/filesystem/handles/root.fpas) | Validate relative paths and dispatch rooted operations |
| [handles/rootposix.fpas](../../../../src/fpas/runtime/native/runtime/host/filesystem/handles/rootposix.fpas), [handles/rootwindows.fpas](../../../../src/fpas/runtime/native/runtime/host/filesystem/handles/rootwindows.fpas) | Open descendants and act on entries relative to an open directory |
| [handles/windowsrelative.fpas](../../../../src/fpas/runtime/native/runtime/host/filesystem/handles/windowsrelative.fpas) | Open and rename Windows entries relative to a native handle |
| [handles/temporary.fpas](../../../../src/fpas/runtime/native/runtime/host/filesystem/handles/temporary.fpas) | Reserve unique entries and capture their identity |
| [handles/cursor.fpas](../../../../src/fpas/runtime/native/runtime/host/filesystem/handles/cursor.fpas), [handles/cursorplatform.fpas](../../../../src/fpas/runtime/native/runtime/host/filesystem/handles/cursorplatform.fpas) | Advance directory streams and return packed entries |

### Native directory watches

FPAS opens a directory watch, polls to a monotonic deadline, and packs event
tags and relative paths. Linux uses inotify. Recursive watches rebuild
registrations after directory additions, removals, or moves and request a
rescan. Windows uses an overlapped read with `ReadDirectoryChangesW`. When the
watch closes, it drains the pending read before freeing the event buffer.
A worker checks cancellation between short waits.

| Source | Responsibility |
| --- | --- |
| [watches.fpas](../../../../src/fpas/runtime/native/runtime/host/filesystem/watches.fpas) | Dispatch watch requests, enforce deadlines, and transfer owned results |
| [watches/linux.fpas](../../../../src/fpas/runtime/native/runtime/host/filesystem/watches/linux.fpas), [watches/windows.fpas](../../../../src/fpas/runtime/native/runtime/host/filesystem/watches/windows.fpas) | Register watches, decode notifications, and release platform state |
| [watches/linuxlabels.fpas](../../../../src/fpas/runtime/native/runtime/host/filesystem/watches/linuxlabels.fpas) | Map inotify watch descriptors to relative paths |
| [watches/events.fpas](../../../../src/fpas/runtime/native/runtime/host/filesystem/watches/events.fpas) | Pack tagged paths for the host reply |

### Native file locks

FPAS acquires exclusive locks with `flock` on Linux and `LockFileEx` on Windows.
It checks the monotonic deadline and worker cancellation between attempts.
FPAS keeps the native handle in a resource slot until the guest releases
the lock or the session closes.

[File lock routines](../../../../src/fpas/runtime/native/runtime/host/filesystem/locks.fpas)

## Native resource slots

The session reserves a shared slot before opening a resource and publishes a
new token on success. If all slots are in use, the table allocates a block
of 256 slots. Existing slots keep their addresses as the table grows.
FPAS tries the index given by the low eight token bits in each block, then checks the other indexes.
A lookup always checks the full token. A reopened slot receives a new token.

The table retains each native address and its release operation. A request
borrows a slot until its operating system call finishes. Closing a busy duplex resource outside a task waits on the resource gate condition. TCP and UDP permit [one transfer per direction](native-tcp.md#host-operations).
TLS also permits [one reader and one writer](native-tls.md#duplex-transfers) per context.
[Named pipes](../../std/io/pipes.md#task-scheduling) allow one transfer per direction.
[Child streams](native-child-processes.md#streams-and-release) reserve stdin, stdout and stderr separately.
The table lock is free during the operating system call.

Release detaches the slot and frees the resource. After the workers join,
session shutdown releases remaining entries and frees the blocks. Temporary
entries retain their original identity so cleanup can detect a path that
refers to a different file.

The [resource tests](../../../../tests/native/io/resources.fpas) check slot reuse, collisions and access to the oldest of 513 open files.
It also checks that `check` and `build` reject a scheduled read that captures a socket owner.

| Source | Responsibility |
| --- | --- |
| [host/resources.fpas](../../../../src/fpas/runtime/native/runtime/host/resources.fpas) | Reservation, lookup, and release of native resources |
| [resources/catalog.fpas](../../../../src/fpas/runtime/native/runtime/host/resources/catalog.fpas) | Identify acquisition and release operations |
| [resources/temporary.fpas](../../../../src/fpas/runtime/native/runtime/host/resources/temporary.fpas) | Temporary entry ownership, publication, and cleanup |

## Native channels

FPAS manages named pipe listeners and streams. A single-client listener
accepts on demand during reads, writes, or write shutdown. A reusable
listener returns an owned stream for each accept. The dispatcher parks a
task during pipe I/O. Connecting to a busy pipe uses bounded retry waits.

Linux waits for Unix socket readiness with `epoll`. When a listener closes,
it removes the socket path if the device and inode still match. Windows uses
overlapped I/O on local message pipes and delivers completions through IOCP.
On timeout or cancellation, it drains the completion before freeing the
operation's buffer. Access is restricted to the current user. A frame tag
distinguishes data from write shutdown on Windows. The read side remains
available after write shutdown on both platforms.

| Source | Responsibility |
| --- | --- |
| [host/pipes.fpas](../../../../src/fpas/runtime/native/runtime/host/pipes.fpas) | Dispatch requests and transfer owned read buffers |
| [pipes/posix.fpas](../../../../src/fpas/runtime/native/runtime/host/pipes/posix.fpas) | Unix socket listeners, stream transfers, and path cleanup |
| [pipes/posixconnection.fpas](../../../../src/fpas/runtime/native/runtime/host/pipes/posixconnection.fpas) | Nonblocking connect and accept |
| [pipes/windows.fpas](../../../../src/fpas/runtime/native/runtime/host/pipes/windows.fpas) | Win32 pipe instances, message framing, and half-close |
| [pipes/windowsio.fpas](../../../../src/fpas/runtime/native/runtime/host/pipes/windowsio.fpas) | Overlapped requests and completion cleanup |
| [pipes/windowssecurity.fpas](../../../../src/fpas/runtime/native/runtime/host/pipes/windowssecurity.fpas) | Current-user access control for Win32 pipe creation |
| [host/waiting.fpas](../../../../src/fpas/runtime/native/runtime/host/waiting.fpas) | Monotonic timeouts and cancellation checkpoints |

## Native terminal sessions

The terminal open adapters check input and output separately and return
a missing-input, missing-output, or missing-both error. The
[attachment fixture](../../../../tests/native/process/terminal_attachments.fpas)
and [native terminal tests](../../../../tests/native/process/terminalexamples.fpas)
verify these cases.

FPAS enters the alternate screen and saves the original terminal modes.
Linux polls the input descriptor and decodes UTF-8 and terminal escape
sequences. Windows reads console input records and also handles escape
sequences delivered through virtual terminal input. Both paths report
keys, text, pointer events, viewport changes, and timeouts through
[`Std.Console`](../../std/console.md). The host session allows one open
terminal and asks FPAS to restore it on release or shutdown. The session
also saves the original modes for an immediate exit after a repeated
[termination request](native-process.md#termination-requests).

`process.terminal_info` takes no arguments and returns a `uint64`.
Bits 0 and 1 identify terminals on stdout and stderr. Bit 2 enables terminal styling.
Bits 8 through 23 contain the available stderr columns for styled output.

`console.open` acquires the owned `Terminal` resource and `console.release` releases it.
Manual input and rendering use separate reservations for `console.read` and `console.size`.
`console.share` borrows the owner token. `console.shared_size` checks the token before reading the viewport.
The size result packs columns and rows into the two low 16-bit fields.
The read result packs the event tag and modifiers into the two low bytes.
Three 16-bit fields follow for column, row, and event detail.
Key and text events store the key code or Unicode scalar in the column and row fields.
The wheel detail holds a signed 16-bit delta. A zero result indicates a timeout.

| Source | Responsibility |
| --- | --- |
| [host/terminal.fpas](../../../../src/fpas/runtime/native/runtime/host/terminal.fpas) | Dispatch terminal requests and publish results |
| [terminal/posix.fpas](../../../../src/fpas/runtime/native/runtime/host/terminal/posix.fpas) | Linux terminal modes, polling, viewport, and input |
| [terminal/windows.fpas](../../../../src/fpas/runtime/native/runtime/host/terminal/windows.fpas) | Win32 console modes, viewport, and input records |
| [terminal/windowskeys.fpas](../../../../src/fpas/runtime/native/runtime/host/terminal/windowskeys.fpas) | Map Win32 virtual keys and modifiers to console events |
| [terminal/input.fpas](../../../../src/fpas/runtime/native/runtime/host/terminal/input.fpas) | Incremental UTF-8 and escape sequence decoding |
| [terminal/control.fpas](../../../../src/fpas/runtime/native/runtime/host/terminal/control.fpas) | Terminal key and pointer escape sequences and attachment errors |
| [terminal/events.fpas](../../../../src/fpas/runtime/native/runtime/host/terminal/events.fpas) | Packed terminal events and screen mode sequences |

## Native scheduling

A task batch admits as many tasks at once as its concurrency limit allows.
A dependency graph admits every ready node.
The ready queue tracks dependencies in time proportional to the number of nodes and edges.
The scheduler publishes graph and batch results in declaration order.

Tasks yield after a fixed number of polls at routine entries and loop back edges.
The dispatcher can run top-level task batches, task scopes, and eligible
[parallel graphs](../../language/concurrency/parallel.md#cpu-budget) on several OS
threads. It starts CPU workers as tasks need them and caches an idle owned pool
until process shutdown so repeated parallel work avoids spawning new OS threads.
Each task resumes on the same worker, and the number of admitted tasks can exceed the number of workers.
`Tasks.Cpu.Open` caps `CpuPoolWidth` to the requested maximum while preserving the cached capacity in `CpuPoolBudget`.
I/O workers continue requests while tasks wait or use the CPU.

Task batches and task scopes use the default CPU budget, one fewer than the
number of CPUs the OS lets the process use. With two or fewer CPUs, one thread
runs the tasks. Nested groups in an independent scope can use its available
CPU budget. Concurrent nested groups reserve from the same budget. Other
nested groups use the current thread. The debugger, profiler, and runtime
overrides use cooperative scheduling for CPU groups. Reachable dynamic C
imports restrict CPU groups to independent scopes. Scalar imports from `Std.Math`
bind through the OS loader and can run on CPU workers.
[C library binding](../compiler/native-libraries.md#load-time-math-imports)

[Parallel array generation](../../language/concurrency/parallel.md#data-parallel-arrays) uses the same worker limit.
The group roots the result array before starting its tasks. Each task writes to a disjoint range.
The serial path fills the same array on the calling thread.

The compiler enables CPU workers for graphs whose direct call chains use managed
computation and have no host operations, nested graphs, indirect calls, or
resource ownership transitions. The dispatcher publishes completed graph nodes
before admitting their dependents.

CPU workers use thread-local execution cells and poll for cancellation and
heap safepoints. Small-object allocations from [worker pages](../compiler/native-heap.md#worker-pages)
and cached interning lookups run without pausing other workers. Page claims,
large allocations, interning misses, ARC commits and task handles use exclusive access to shared runtime state.
The [mailbox protocol](#native-mailboxes) also requires exclusive access for some operations.
Workers read the exclusive request flag with acquire ordering. The gate still serializes group changes and cleanup.
A task that holds exclusive access releases it when it yields and reacquires it before it resumes the operation.
ARC counts dispatcher frames, suspended task frames and pending results.
Workers publish graph results in frame slots. Batch results enter a managed array through its field writer.

A task that waits for an I/O worker or a timeout parks instead of yielding. A task that waits
in `Send` or `Join` blocks. Parked and blocked tasks stay in the ready queue and check their
condition again when they resume. When admitted tasks outnumber CPU workers, a task yields
before claiming an I/O worker. Mailbox updates, cancellation requests, started tasks, and
finished tasks increase an atomic 64-bit progress counter modulo 2⁶⁴.
A separate atomic exchange lets one blocked task claim and clear a deadlock signal. Before a CPU group sleeps, every admitted task
must have parked with the current progress counter and wakeup ticket. A worker completion
changes the ticket, so tasks outside the last CPU round get another turn.
An idle nested group parks or blocks its owner task. An idle top-level group waits for
a wakeup, I/O readiness, or the earliest deadline. When all its tasks block, the scheduler signals
a deadlock. The next blocked wait to resume fails with the deadlock diagnostic, and the group
cancels and cleans up its other tasks.
When a task fails, the scheduler stops admission and waits for active tasks to finish cleanup.
It reports graph nodes that depend on a failed value as blocked.
ARC retains the references in suspended frames, borrows and pending failures.

A task reserves 8 MiB of stack. On Linux, FPAS maps the stack between two guard pages.
It registers an FPAS callback with `makecontext` and switches stacks with `swapcontext`.
On Windows, `CreateFiberEx` registers the callback and reserves the stack with the default initial commit.
An active fiber can host a nested group. FPAS reads the current fiber with the
[runtime image primitive](../compiler/compiler-ir.md#runtime-image-addresses).
After a task returns, another task in the same group can reuse the context.
FPAS allocates a separate execution for each task and links it into the active execution list.
The scheduler updates the active execution before calling the platform switch.
FPAS invokes graph routines and task functions with the native calling convention.
The join releases idle contexts after all tasks finish. It retains failed
executions until FPAS reports their failures. Borrowed dispatcher fibers stay active.

| Source | Responsibility |
| --- | --- |
| [tasks.fpas](../../../../src/fpas/runtime/native/runtime/tasks.fpas) | Dispatch, polling, and cancellation |
| [tasks/stack.fpas](../../../../src/fpas/runtime/native/runtime/tasks/stack.fpas) | Task stack entry and result roots |
| [tasks/groups.fpas](../../../../src/fpas/runtime/native/runtime/tasks/groups.fpas) | Graph, task batch, and task scope setup, join, and result publication |
| [tasks/graph.fpas](../../../../src/fpas/runtime/native/runtime/tasks/graph.fpas) | Dependency transitions, blocked nodes, and argument slots |
| [tasks/lifetime.fpas](../../../../src/fpas/runtime/native/runtime/tasks/lifetime.fpas) | Join storage, task admission, execution links, and context lifetime |
| [tasks/execution.fpas](../../../../src/fpas/runtime/native/runtime/tasks/execution.fpas) | Active execution, stack switching, and task completion |
| [tasks/failures.fpas](../../../../src/fpas/runtime/native/runtime/tasks/failures.fpas) | Primary and related failures, blocked nodes, and join cleanup |
| [tasks/context.fpas](../../../../src/fpas/runtime/native/runtime/tasks/context.fpas) | Context pool |
| [context/platform.fpas](../../../../src/fpas/runtime/native/runtime/tasks/context/platform.fpas) | Guarded stacks, fibers, and switches |
| [tasks/cpu.fpas](../../../../src/fpas/runtime/native/runtime/tasks/cpu.fpas) | CPU worker lifetime, stack affinity, and dispatch |
| [tasks/threads.fpas](../../../../src/fpas/runtime/native/runtime/tasks/threads.fpas) | CPU budget, thread-local state, and heap safepoints |
| [tasks/threads/platform.fpas](../../../../src/fpas/runtime/native/runtime/tasks/threads/platform.fpas) | CPU affinity and platform thread-local keys |
| [tasks.h](../../../../src/bootstrap/runtime/tasks.h) | Native execution and graph interface |
| [task_state.h](../../../../src/bootstrap/runtime/task_state.h) | Task and group storage |
| [task_layout.h](../../../../src/bootstrap/runtime/task_layout.h) | Scheduler protocol checks |
| [context_bridge.c](../../../../src/bootstrap/runtime/context_bridge.c) | Context layout and runtime ABI checks |

| Test | What it checks |
| --- | --- |
| [Native runtime](../../../../tests/native/runtime/runtime.fpas) | Parallel dependencies, concurrent host I/O, cancellation and cleanup |
| [Native streams](../../../../tests/native/process/streams.fpas) | Redirected terminal detection, clock values and environment lookups |
| [Graph failure](../../../../tests/fpas/runtime/parallel-failure.fpas) | A failure blocks direct and transitive dependents. |
| [CPU graph](../../../../tests/fpas/runtime/parallel-cpu.fpas) | Percentage limits, dependency values and allocation under ARC stress |
| [Task batches](../../../../tests/fpas/runtime/task-batches.fpas) | Results across successive tasks and nested groups |
| [Scalar math](../../../../tests/fpas/runtime/task-batch-math.fpas) | Result order and float formatting with worker-compatible C imports |
| [Context reuse](../../../../tests/fpas/runtime/context-reuse.fpas) | Nested groups run more tasks than available contexts under ARC stress. |
| [Batch width](../../../../tests/fpas/runtime/task-batch-width.fpas) | The scheduler admits all 65 tasks before any task can finish. |
| [Task workers](../../../../tests/fpas/runtime/task-workers.fpas) | Concurrent starts, nested batches, joins and managed mailbox values under ARC stress |
| [Idle group](../../../../tests/native/profile/idle_fixture.fpas) and [profile test](../../../../tests/native/profile/profile.fpas) | The group sleeps while all tasks wait for I/O workers. |

`Runtime.Layout` defines the operation IDs, states, and byte offsets for both services.
The [compiler layout table](../../../../src/fpas/compiler/compiler/source/target/layout.fpas) and its
[host adapter table](../../../../src/fpas/compiler/compiler/source/target/layout/host.fpas) supply these constants without a managed global load.

## Native task scopes

[`Std.Execution.Tasks`](../../std/execution/tasks.md) runs each scope as a dynamic task group.
The group can run task 0 (the body) and up to `Limit` children.
Each `Start` appends a task. In each round, the scheduler admits new tasks in start order.

The group stores a table in a reference array that the root stack keeps alive. Field `2 * I`
holds the function of task `I` and field `2 * I + 1` holds its outcome. A full table doubles.
A cleared function without an outcome marks a cancelled task. A task that the scope admitted is
running. When the body stops, the scope stops admission and cancels the remaining tasks.

Each scope gets a 32-bit serial that the runtime never reuses. A handle carries that serial and
the task index. Each operation searches the groups that enclose the active task for the serial.
Use of a handle outside its scope produces a runtime diagnostic.

`Cancel` clears the function of a pending task. For a running task it sets the stop flag of that
task and links the flag into its cancellation record. The task observes the flag at its next
poll. `Join` blocks the waiting task until the joined task stops. It unwinds when the waiting
task is cancelled.

Only `Std.Execution.Tasks`, `Std.Execution.Threads` and `Std.Execution.Mailboxes` can import `Std.Execution.Native`.
The compiler emits [`RUN_BATCH` for `Batch` and `TASK_CALL` for the other operations](../compiler/compiler-ir.md#task-scope-calls).

| Source | Responsibility |
| --- | --- |
| [tasks/scopes.fpas](../../../../src/fpas/runtime/native/runtime/tasks/scopes.fpas) | Scope serials, task table, start, state, outcome, cancellation, and join |
| [abi/tasks.fpas](../../../../src/fpas/runtime/native/runtime/abi/tasks.fpas) | `fpn_task_call` and the group entry points |
| [taskintrinsics.fpas](../../../../src/fpas/compiler/compiler/lowering/expressions/intrinsics/taskintrinsics.fpas) | Type checks and lowering of `Std.Execution.Native` |

The [task contract](../../../../tests/fpas/std/execution/tasks.fpas) and [ended scope](../../../../tests/fpas/std/execution/tasks-ended.fpas) fixtures cover runtime behavior.

### Independent task scopes

[`Threads.Run`](../../std/execution/threads.md) runs task 0 on the calling thread.
A dispatcher assigns each child and its stack to one reusable OS thread until completion.
The threads share the heap and scheduler gate. The dispatcher joins them after cancellation and cleanup.

Mailbox transfers can wake the dispatcher. It checks for admission or termination before it pauses other workers.
It checks admission again after it acquires exclusive access.

When task 0 blocks, it checks whether all its children also block at the same progress count.
If a child can still run, the next child to block wakes task 0 for another check.
When no task can progress, task 0 resumes immediately to report the deadlock.

Only the dispatcher consumes OS events in an independent scope.
The body and child threads wait on a shared condition until their deadline or a change in the wakeup ticket.
The [atomic wakeup word](../compiler/atomics.md#scheduler-notifications) tracks both waits.
A notification advances its generation. It skips the OS queue and condition lock when neither has a registered waiter.
The [wakeup test](../../../../tests/fpas/runtime/task-wakeup.fpas) combines timeouts, worker I/O and a full reply queue.

The emitter brackets C calls with `fpn_foreign_enter` and `fpn_foreign_leave`
when the program uses independent scopes or managed C callbacks. An
independent worker leaves the scheduler gate during the C call. The
runtime retains its FPAS frames and the strings passed to C.
The emitter preserves the C result while the worker reenters the gate.
The [callback stub](../../../../src/fpas/compiler/compiler/backend/x64/stubs.fpas)
reenters the gate before calling the FPAS adapter and leaves after it returns.

The [debugger](../compiler/native-debugger.md) and [profiler](../compiler/native-profiling.md) use the
same gate for their shared instrumentation state.

| Source | Responsibility |
| --- | --- |
| [tasks/background.fpas](../../../../src/fpas/runtime/native/runtime/tasks/background.fpas) | Caller loop, admission, and shutdown |
| [tasks/carriers.fpas](../../../../src/fpas/runtime/native/runtime/tasks/carriers.fpas) | Elastic task threads and stack affinity |
| [tasks/wakeup.fpas](../../../../src/fpas/runtime/native/runtime/tasks/wakeup.fpas) | Wakeup condition for idle independent dispatchers |
| [runtime/foreign.fpas](../../../../src/fpas/runtime/native/runtime/foreign.fpas) | Gate transitions and C string pointers |
| [machine/foreign.fpas](../../../../src/fpas/compiler/compiler/backend/x64/machine/foreign.fpas) | C call emission and return register preservation |

## Native mailboxes

[`Std.Execution.Mailboxes`](../../std/execution/mailboxes.md) uses a reference array.
Field 0 stores the head, count, capacity, and closed flag in a raw array.
Fields 1 and 2 hold `TimedOut` and `Closed`. The ring of `Received` values starts at field 3.
[Trial deletion](../compiler/native-heap.md#cycles) releases cycles through undelivered messages.
After the first write in an ARC batch, workers can send, offer, or receive immediately
under the scheduler lock. They update the ring, cycle list, and progress counter together,
then release the lock before waking waiters.
On a full ring, an independent child can save the progress count under the lock, release the lock and block.
The child checks the ring again on each wakeup.
The first write, close, cancellation, a pending deadlock and other blocking operations require exclusive access.

On a full mailbox, `Send` blocks in a task and reports deadlock outside a task.
On an empty mailbox, `Receive` waits up to the timeout on the monotonic clock.

| Source | Responsibility |
| --- | --- |
| [tasks/mailboxes.fpas](../../../../src/fpas/runtime/native/runtime/tasks/mailboxes.fpas) | Mailbox storage, send, offer, receive, and close |

The [mailbox tests](../../../../tests/fpas/std/execution/mailboxes.fpas) cover delivery and
[deadlock](../../../../tests/fpas/std/execution/mailboxes-deadlock.fpas).
