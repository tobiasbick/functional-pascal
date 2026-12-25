# Native x86-64 compiler

`fpas build` compiles a standalone FPAS program to a native executable:
an ELF binary on x86-64 Linux (with glibc) or a PE32+ `.exe` on x86-64 Windows.

```sh
cmake -S . -B .bootstrap -DCMAKE_BUILD_TYPE=Release
cmake --build .bootstrap --config Release
bin/fpas build --help
bin/fpas build hello.fpas ./hello
./hello
```

The executable embeds the FPAS runtime. See [CLI and diagnostics](../cli/cli.md) for
incremental builds and executable publication.
Linux binaries use glibc, `libm`, and any other C libraries the program imports.
Windows binaries use system libraries, including `ucrtbase.dll`, and any
other C libraries the program imports.

The compiler passes typed IR to its FPAS native emitter.
The emitter verifies the IR and lowers reachable routines to x86-64.
Both writers place reachable program and runtime routines in one code segment
and set the entry to generated x86-64 code. The ELF writer emits load segments,
dynamic symbols, and loader relocations. The PE32+ writer emits sections and
import descriptors.
The [FPAS library loader](native-libraries.md) resolves dynamic C imports.

## Native bootstrap

The C bootstrap translates the [FPAS runtime sources](../../../../src/fpas/runtime/runtime.fpas)
to C for Stage 1. `fpas-bootstrap` builds Stage 1 from
`src/fpas/compiler/bootstrap.fpas`.

Stage 1 builds the [runtime archive](../build/runtime-archive.md) and the native compiler with the [FPAS backend](native-backend.md).
For [distribution](../build/distribution.md#verification), that compiler rebuilds the runtime and then itself.
Both outputs must match the Stage 1 outputs byte for byte.

```sh
bin/fpas test --timeout-ms 600000 --filter PublishedCompilerReproducesItself tests/native/native-tests.fpasproj
```

The test builds the compiler from its source in a fresh directory and compares
the resulting executable with the published compiler byte for byte.

## Compiler IR

Frontend lowering constructs an in-memory typed SSA module
(`Compiler.Ssa.Program.Module`) with block-parameter `Ssa.Graph` bodies,
bounded metadata tables for strings, constants, types, globals, host imports,
C imports, and execution graphs, and an eight-byte owner identifier.
[Native emission](compiler-ir.md#native-emission) receives the module and an
output path. The module includes the runtime signatures used by the linker.
The backend verifies the module and selects each routine into
[in-memory machine IR](native-backend.md#machine-code-stage) before encoding.
Native builds publish ELF or PE32+ executables.
The executable ends with `FPASOUT1`, the owner identifier, and a little-endian 32-bit FNV-1a checksum of all preceding bytes.
The owner identifies the source or root project independently of the cache directory.
The frontend computes the owner identifier before it assembles the SSA module.

Each routine can carry runtime trace points that map routine-local sites to a
path string index and a one-based source line in site order.

In debug builds, each routine can carry debugger bindings that map a pinned
slot and name string index to its visible site range. The module verifier
checks indices and ranges before code generation.

The compiler hashes executables with `fs.digest` and loaded source bytes
with `bytes.digest`. The FPAS runtime streams executable bytes and returns
the length and SHA-256 digest. See the
[digest signatures](compiler-ir.md#content-digest-imports) and
[runtime support](../runtime/runtime-support.md#content-digests).

## Native operation examples

- Use functions, lexical closures, local values, branches, and loops.
- Use checked integer addition, subtraction, multiplication, negation,
  `div`, and `mod`. Use bit operations and ordered comparisons on
  integers up to 128 bits. Use strings, records, and basic option and
  result operations.
- Convert between primitive signed and unsigned integers up to 128 bits.
  The target type must represent the source value exactly.
- Use distinct integer types and checked integer subranges.
- Compare fieldless enum values by their backing ordinals.
- Build arrays with literals and `array.CreateFilled()`. Concatenate arrays
  and replace individual elements. An element assignment preserves aliases
  to the old array value.
- Initialize globals in declaration order. Read and update records and
  dictionaries with value semantics. Borrow disjoint places in a mutable
  value and release their authority at the end of scope.
- Use `float64` addition, subtraction, multiplication, division, negation,
  and comparisons. The emitter uses scalar SSE2 with round-to-nearest
  ties-to-even and preserves subnormals and signed zero. Division by either
  sign of zero and an out-of-range result cause a runtime failure.
- Use `float16`, `float32`, `float128`, and `decimal` with checked
  arithmetic and comparisons. `float16` and `float32` values fit in one untraced word.
  The runtime embeds the FPAS
  [numeric support](../runtime/runtime-support.md#numeric-support) for this arithmetic.
- Convert between the integer, binary floating-point, and decimal formats.
  Conversion to an integer requires an integral value in the target range.
- Read UTF-8 arguments with `Std.Process.Arguments()`. The array excludes
  the executable name and preserves empty arguments.
- Open an owned stdout writer with `Std.Io.Streams.OpenStdout()`. Use
  `Std.Io.Fs.File.WriteChunk()` or `WriteAll()` to write bytes, including
  zero bytes. Text and byte writes keep their order. Releasing the writer
  leaves the process descriptor open.
- Read and write regular files, use temporary directories, and start a child
  process with binary pipes.
- Use `using const` with owned records, variants, arrays, and dictionaries.
  Scope cleanup releases registered resources in reverse order. A compound
  owner releases its remaining children in reverse field order. A dictionary
  releases an owner displaced by a duplicate key during construction.
  The runtime also releases temporary owners and finishes pending cleanup
  during a reported failure.
- Use `external` with the integer, floating-point, string, and C pointer types in
  [C imports](../../language/functions/c-imports.md). Calls use the System V
  AMD64 ABI on Linux and the Microsoft x64 ABI on Windows. The runtime tries
  filenames for its host OS from the declaration in order.
  It rejects embedded NUL bytes in string arguments and non-finite float results.
  A C pointer is a non-managed word. Optional pointers map `None` to C `NULL`.

Managed frames record [direct references](native-ownership.md#direct-reference-operations) and publish the remaining [strong holds](native-backend.md#stack-maps).
The [native heap](native-heap.md) uses Perceus-style automatic reference counting.
The compiler emits direct retains and drops. The runtime groups pending native references and field changes into transfers.
When a count reaches zero, the runtime releases the children and clears weak observations before it reuses storage.

`FPAS_NATIVE_ARC_STATS=1` reports shared and local transfers, live bytes, peak managed bytes, frame visits and reuse counts.
See [heap settings](native-heap.md#heap-settings) for the limit and the audit.
The native tests check that no managed bytes remain after shutdown.

`ALLOC` and `FREE` call `fpn_raw_allocate` and `fpn_raw_free`.
`LOAD_U64`, `STORE_U64`, `LOAD_ADDRESS`, and `STORE_ADDRESS` use one x86-64 `mov`.
`LOAD_U8` and `STORE_U8` use one byte `mov`. Each address is untraced.
See [Raw memory](compiler-ir.md#raw-memory).

A runtime routine keeps its registers below `rbp` and does not install an
`FpnFrame`. Its prologue copies parameters from the argument pointer. Its
return leaves that frame and returns the value in `RAX`. Overflow, division
by zero, and `RAW_ABORT` call `fpn_raw_fail`.
See [Runtime routines](../runtime/runtime-bindings.md).
The SDK runtime calls [managed services](../runtime/runtime-bindings.md#managed-runtime-services)
for native allocation and diagnostic unwind. FPAS invokes owner release routines.

A bound runtime entry adds a platform stub to the same image. The stub
saves the platform arguments in address order. It passes their address as
the argument block and passes a zero closure. It calls the runtime routine.
The FPAS emitter uses relative calls to the selected stub and resolves
callback addresses in the same image. The C bootstrap registers its callback
stubs at startup with `fpn_use_runtime_hook`.
Windows passes the arguments in `RCX`, `RDX`, `R8`, and `R9`. System V
passes the first four arguments in `RDI`, `RSI`, `RDX`, and `RCX`.

The [frame fixture](../../../../tests/fpas/runtime/frame-holds.fpas) checks live values across calls under ARC stress.
The C bootstrap publishes the reference flags of initialized slots.
The FPAS compiler also supplies a precise stack map for each call in an optimized routine.

```sh
bin/fpas test --timeout-ms 600000 tests/native/native-tests.fpasproj
```

The suite builds and starts native executables. It checks exact output bytes
for empty, UTF-8, and long arguments, binary stdin and stderr, local pipes,
atomic publication and builds from a relocated SDK. On Linux it reads the ELF
dynamic table of the relocated compiler and its output and checks their
dependencies. The compiler foundation fixture exercises globals, borrows,
dictionaries, UTF-8 indexing and files.
The [process tree fixture](../../../../tests/native/process/process_tree.fpas) checks that
stopping a child releases a lock held by its own child.
The [foreign fixture tests](../../../../tests/native/ffi/foreign.fpas) run the C fixture clients under ARC stress.
The [terminal tests](../../../../tests/native/process/terminal.fpas) exercise interactive console sessions, Linux foreground process groups, and stdout write failures.

## Frame and object layout

Use the [frame and object layout](native-layout.md) for field widths, byte offsets, object kinds, and borrow paths.

## Runtime collections

The runtime stores dictionary entries in insertion order.
Larger allocations have an open-addressed key index.
Each bucket stores a key's field offset plus one. Zero marks an empty bucket.
For up to 32,768 key and value pairs of capacity, each bucket uses 16 bits. Larger tables use 32 bits.
Key lookup uses language equality. The [dictionary tag](native-layout.md#object-kinds) identifies `float16`, `float32` and `float64` keys.
Comparison and hashing treat signed zeros as equal. Stored keys keep their bits.
The [hash function](../../../../src/fpas/runtime/native/runtime/comparison/hashing.fpas)
samples the start, middle and end of large arrays that use bytewise equality.
For other composite keys, it divides the field budget among children and samples both ends of wide values.
Key lookup always compares the keys to resolve collisions.

The [equality check](../../../../src/fpas/runtime/native/runtime/comparison/equality.fpas)
compares shallow values directly. It limits direct recursion to 24 calls and four branching levels.
A record with one reference extends a chain without adding a branch.
The check can compare two words at a time in strings and scalar arrays.
For `float64` arrays, it checks differing words for opposite signs of zero.
It records pairs of objects and their types for deep structures and wide nested containers.
The [work list](../../../../src/fpas/runtime/native/runtime/comparison/pairs.fpas)
stores the next field for each parent during a depth-first traversal.
The runtime skips a pair that the list already contains. It stops at the first difference and releases the list.

The runtime can update an exclusive dictionary in place.
Growing an exclusive dictionary calls `Objects.ShareChildren` on the new flat copy.
Removal closes the gap in the probe sequence and moves later key and value pairs one place to the left.
It adjusts the packed offsets in the index one word at a time. Removing the last pair skips this scan.
The dictionary keeps its capacity for later insertions.

For a shared dictionary with at least 32 entries and no owned values,
an update to an existing key can reuse the keys and index.
The [dictionary snapshot](../../../../src/fpas/runtime/native/runtime/dictionaries/snapshots.fpas)
refers to one flat dictionary and stores up to 16 changed value slots.
Another write to the same slot replaces that change in the new snapshot.
Snapshots never form a chain. A new key, a removal, a mutable borrow or
a seventeenth distinct change produces a flat copy.

The runtime reads and writes one-byte and two-byte array elements directly.
It stores the low byte first and extends the sign of a signed integer on read.

The SDK uses the typed [collection operations](compiler-ir.md#collection-operations)
for optional lookup, removal, and array slices.

Source [native dictionary](../../../../src/fpas/runtime/native/runtime/dictionaries.fpas).
The [dictionary key test](../../../../tests/fpas/runtime/dictionary-keys.fpas)
checks that replacing a value preserves the original key.
The [value equality test](../../../../tests/fpas/runtime/value-equality.fpas)
checks deep trees and shared subtrees in comparisons, membership tests and dictionary lookups.
It also checks differences at each byte position and distinguishes integer sign bits from floating-point zeros.
The [array membership test](../../../../tests/fpas/runtime/array-membership.fpas)
checks integer widths, characters, floating-point zeros and raw bit patterns.
It also checks that writes preserve neighboring elements and older snapshots.
The [collection runtime fixture](../../../../tests/native/runtime/collection_arc.fpas)
checks packed array keys, snapshot lifetimes, removal of managed keys and values, borrowed writes and slice bounds under ARC stress.
Its `pacing` mode keeps reference arrays live across [ARC commits](native-heap.md#reference-counts).
The test checks the number of transfers and peak heap usage.

## Runtime diagnostics

A standalone FPAS program writes its runtime diagnostic and FPAS stack trace to stderr.
Each mapped frame names its routine, source file, and one-based line. The
failing frame comes first, followed by the callers. Parallel task failures
include the stack of the failed task and the enclosing call.
The [frame visitor](../../../../src/fpas/runtime/native/runtime/frames.fpas) skips temporary roots when it locates the caller's return address.
The [stack trace test](../../../../tests/native/runtime/stacktrace.fpas) checks the call site for a [failed task](../../../../tests/native/runtime/task_trace.fpas).

For a structured assertion, the native emitter retains the operand layouts needed
to display both values. The runtime selects the first mapped caller outside
`Std.Test.Assert`. A test child consumes the private `FPAS_TEST_DIAGNOSTICS`
setting at startup. The runner selects `jsonl-v1` for compact diagnostics or
`jsonl-v1-verbose` to include stack traces. On assertion failure the child writes
one JSON record to stderr. The record starts with ASCII RS (30) and ends with LF.
The runner extracts the record and reads the source line from the verified compilation inputs.

FPAS formats the diagnostic message, stack trace, assertion call site, and
both assertion values. Text output indents continuation lines under each value.
The JSON writer escapes line endings, quotes, backslashes and other control characters.
It limits each value preview to 2,048 bytes and writes the record to stderr
with `write` or `WriteFile`. Numeric values use the
[numeric support](../runtime/runtime-support.md#numeric-support) through a runtime service.

A failed `Unwrap` raises the result with its type layout. The runtime uses the
same value preview to report the error payload and any native I/O code.

The runtime captures up to 64 frames before it releases resources.
A [stack overflow](../runtime/native-process.md#stack-overflow) reports `FP5108` with the same trace format.
The executable contains the routine names and source paths used at build time.
An `<sdk>/std/` path identifies a file below the standard library root shown by
`fpas env`.

[Runtime failure formatting](../../../../src/fpas/runtime/native/runtime/diagnostics.fpas) and [managed failure messages](../../../../src/fpas/runtime/native/runtime/diagnostics/messages.fpas) share `Fail` and `FailPrefix`.
[Text buffers](../../../../src/fpas/runtime/native/runtime/text.fpas) provide `FormatDecimal` for decimal formatting routines.

## Native debugger

Debug builds call the debugger before mapped instructions. The debugger reads
named slots from the shadow stack and reports lexical bindings.
The CLI launches the program in a scoped directory and forwards its JSON Lines.
See [Debugging FPAS programs](../cli/debugging.md) for commands.

See [native debugger implementation](native-debugger.md) for the session and runtime sources.
Tests [debuggee](../../../../tests/native/debugger/debugger.fpas),
[live debugger client](../../../../tests/native/debugger/debugger_live.fpas), and
[debugger tests](../../../../tests/native/debugger/debuggertests.fpas).

## Native profiler

Normal native builds include opt-in profiling hooks controlled by `FPAS_PROFILE_OUTPUT`.
When unset, profiling stays inactive. When set, the runtime unsets the variable at startup,
tracks routine entries, exits, shadow-stack line locations, managed allocations, garbage
ARC commits, host operations, and cooperative task switches, and writes raw nanosecond
counters to the output file before process exit.
See [Profiling FPAS programs](../cli/profiling.md) for CLI options and the JSON report schema.

See [native profiler implementation](native-profiling.md) for attribution and runtime sources.
Tests [profile fixture](../../../../tests/native/profile/profile_fixture.fpas) and
[profile tests](../../../../tests/native/profile/profile.fpas).

## Native scheduling

See [native execution services](../runtime/native-execution.md#native-scheduling) for
task dispatch, cancellation, and the platform context interface.

## Mandelbrot PBM

The Mandelbrot fixture reads its width through `Std.Process.Arguments()`
and parses it with `Std.Text.Json.TryToInt64()`. Pass a decimal width from
1 to 16000. The FPAS program packs a row at a time and writes the P4 header
and pixel bytes through `Std.Io.Streams` and `Std.Io.Fs.File`. The tests
compare the complete file with reference images at widths 17 and 200.

```sh
cmake --build .bootstrap --config Release --target fpas
bin/fpas build tests/native/numerics/mandelbrot.fpas .bootstrap/mandelbrot-native
.bootstrap/mandelbrot-native 1000 > .bootstrap/mandelbrot.pbm
```

## Source and tests

### Build integration

- [Native build configuration](../../../../cmake/native.cmake)
- [Native object bundle generator](../../../../cmake/embed-binary.cmake)
- [MSVC support objects](../../../../cmake/native-msvc.cmake)

### Code generator (`src/bootstrap/codegen/`)

- [Bootstrap object bundle provider](../../../../src/bootstrap/codegen/bootstrap_runtime.c)
- [Native emission of a verified program](../../../../src/bootstrap/codegen/compile.c)
- [Emitter buffer interface](../../../../src/bootstrap/codegen/buffer.h) and [byte storage](../../../../src/bootstrap/codegen/buffer.c)
- [Executable publication](../../../../src/bootstrap/codegen/publication.c)
- [ELF bootstrap header writer](../../../../src/bootstrap/codegen/elf/bootstrap_header.c)
- [PE bootstrap header writer](../../../../src/bootstrap/codegen/pe/bootstrap_header.c)
- [Compilation interface](../../../../src/bootstrap/codegen/compile.h)
- [Native operations for C runtime generation](../../../../src/bootstrap/runtime/source_ops.h)
- [Target configuration](../../../../src/bootstrap/codegen/target.h)
- [Architecture-neutral codegen image interface](../../../../src/bootstrap/codegen/image.h)
- [Reachable routines](../../../../src/bootstrap/codegen/reachability.c)
- [Load-time C symbols of runtime routines](../../../../src/bootstrap/codegen/platform_symbols.c)
- [x86-64 lowering interface](../../../../src/bootstrap/codegen/x64/x64.h)
- [x86-64 encoder](../../../../src/bootstrap/codegen/x64/encode.c)
- [Assertion value layouts](../../../../src/bootstrap/codegen/x64/assertions.c)
- [x86-64 instruction lowering](../../../../src/bootstrap/codegen/x64/generate.c)
- [Integer instruction lowering](../../../../src/bootstrap/codegen/x64/integer.c)
- [Raw memory instruction lowering](../../../../src/bootstrap/codegen/x64/memory.c)
- [Runtime routine prologue](../../../../src/bootstrap/codegen/x64/runtime.c)
- [Binary floating-point instruction lowering](../../../../src/bootstrap/codegen/x64/floats.c)
- [Borrow and value place lowering](../../../../src/bootstrap/codegen/x64/places.c)
- [x86-64 C call lowering](../../../../src/bootstrap/codegen/x64/foreign.c)
- [C call and library lowering](native-libraries.md#source)
- [Process and stream instruction lowering](../../../../src/bootstrap/codegen/x64/system.c)
- [Structural comparison classification](../../../../src/bootstrap/codegen/x64/comparison.c)
- [Graph and parallel array lowering](../../../../src/bootstrap/codegen/x64/tasks.c)
- [ELF image layout](../../../../src/bootstrap/codegen/elf/writer.c)
- [ELF object reader](../../../../src/bootstrap/codegen/elf/object_input.c)
- [Runtime object linker](../../../../src/bootstrap/codegen/elf/runtime_object.c)
- [Runtime object linker interface](../../../../src/bootstrap/codegen/elf/runtime_object.h)
- [PE32+ image layout](../../../../src/bootstrap/codegen/pe/writer.c)
- [COFF object reader](../../../../src/bootstrap/codegen/pe/coff.c)
- [COFF linker interface](../../../../src/bootstrap/codegen/pe/coff.h)
- [COFF section placement and relocation](../../../../src/bootstrap/codegen/pe/coff_link.c)
- [PE32+ import directory for runtime routine C calls](../../../../src/bootstrap/codegen/pe/imports.c)
- [PE32+ import directory interface](../../../../src/bootstrap/codegen/pe/imports.h)

### FPAS runtime sources

- [Two-Way substring search](../../../../src/fpas/runtime/native/runtime/comparison/twoway.fpas) bounds the work when repeated candidate strings pass the byte filter.
- [Shared runtime state and binding updates](../../../../src/fpas/runtime/native/runtime/state.fpas)
- [Native heap](native-heap.md) for allocation, reference counts, heap settings and weak references
- Object [address arithmetic](../../../../src/fpas/runtime/native/runtime/addressing.fpas), [header access](../../../../src/fpas/runtime/native/runtime/objects.fpas), and [construction](../../../../src/fpas/runtime/native/runtime/construction.fpas)
- [Managed operations](../../../../src/fpas/runtime/native/runtime/managedvalues.fpas), [payload operations](../../../../src/fpas/runtime/native/runtime/values.fpas), [interning](../../../../src/fpas/runtime/native/runtime/interning.fpas), and [cache storage](../../../../src/fpas/runtime/native/runtime/interning/cache.fpas)
- [Aggregates](../../../../src/fpas/runtime/native/runtime/aggregates.fpas), [dictionaries](../../../../src/fpas/runtime/native/runtime/dictionaries.fpas) with their [storage](../../../../src/fpas/runtime/native/runtime/dictionaries/storage.fpas), and [comparisons](../../../../src/fpas/runtime/native/runtime/comparison.fpas)
- [Places](../../../../src/fpas/runtime/native/runtime/places.fpas), [access checks](../../../../src/fpas/runtime/native/runtime/places/guards.fpas), and [exclusive borrows](../../../../src/fpas/runtime/native/runtime/borrows.fpas)
- [Frames](../../../../src/fpas/runtime/native/runtime/frames.fpas), [temporary roots](../../../../src/fpas/runtime/native/runtime/frames/roots.fpas), [owner links](../../../../src/fpas/runtime/native/runtime/owners.fpas), and [scope cleanup](../../../../src/fpas/runtime/native/runtime/scopes.fpas)
- [Assertion reports](../../../../src/fpas/runtime/native/runtime/assertions.fpas), [value previews](../../../../src/fpas/runtime/native/runtime/assertions/values.fpas), [text buffers](../../../../src/fpas/runtime/native/runtime/text.fpas), and [standard error output](../../../../src/fpas/runtime/native/runtime/output.fpas)

### Embedded runtime (`src/bootstrap/runtime/`)

- [Runtime interface](../../../../src/bootstrap/runtime/runtime.h) and [shared frame and object layout](../../../../src/bootstrap/runtime/layout.h)
- [FPAS runtime entry points](../runtime/runtime-abi.md)
- [Process startup and shutdown](../runtime/native-process.md)
- [Untraced block allocation and raw failure](../../../../src/fpas/runtime/native/runtime/abi/raw.fpas)
- [Managed value interface](../../../../src/bootstrap/runtime/heap.h), [heap state layout](../../../../src/bootstrap/runtime/arc.h), and [heap root integration](native-heap.md#frame-holds)
- [Global storage and roots](native-globals.md)
- [Native numbers and C values](native-numerics.md)
- [Managed number representation](../../../../src/bootstrap/runtime/numbers.h)
- [Host imports and task scheduler](../runtime/native-execution.md)
- [Task execution state and graph layouts](../../../../src/bootstrap/runtime/tasks.h)

### Native tests

- [Concurrent host I/O fixture](../../../../tests/fpas/runtime/task-io.fpas)
- [Native FPAS test project](../../../../tests/native/native-tests.fpasproj)
- [Runtime, I/O and ARC tests](../../../../tests/native/runtime/runtime.fpas) and [ARC stress runs](../../../../tests/native/runtime/stress.fpas)
- [Runtime boundary and concurrency regression tests](../../../../tests/native/runtime/regressions.fpas)
- [Size-class page allocator tests](../../../../tests/native/runtime/allocator.fpas) and [page allocator fixture](../../../../tests/native/runtime/page_allocator_arc.fpas)
- [Content digests](../../../../tests/native/io/digests.fpas)
- [Whole-file reads and writes](../../../../tests/native/io/wholefiles.fpas)
- [File timestamps and identity](../../../../tests/native/io/metadata.fpas)
- [ELF shared library dependency reader for tests](../../../../tests/native/toolchain/elf.fpas)
- [Live CLI progress and debugger source tests](../../../../tests/native/toolchain/cliprogress.fpas)
- [Multiline console values, assertion reports and JSON tests](../../../../tests/native/toolchain/multiline.fpas)
- [Cache directory, ownership, and recovery tests](../../../../tests/native/toolchain/cache.fpas)
- [Project and workspace tests](../../../../tests/native/toolchain/toolchain.fpas)
- [PE32+ entry, compiler self-build, and SDK publication tests](../../../../tests/native/toolchain/publication.fpas)
- [Installed SDK guides and runtime archive tests](../../../../tests/native/toolchain/installedsdk.fpas)
- [Runtime source selection and ABI tests](../../../../tests/native/toolchain/runtimesources.fpas)
- [Stream and renderer tests](../../../../tests/native/process/streams.fpas)
- [Terminal, foreground group, and stdout failure tests](../../../../tests/native/process/terminal.fpas)
- [Pseudoterminal raw byte helpers](../../../../tests/native/process/ptybytes.fpas)
- [Linux stdout redirection helper](../../../../tests/native/process/posixstdout.fpas)
- [Linux PTY bindings](../../../../tests/native/process/posixptyapi.fpas) and [Linux PTY session](../../../../tests/native/process/posixpty.fpas)
- [Windows ConPTY bindings](../../../../tests/native/process/windowsconptyapi.fpas) and [Windows ConPTY session](../../../../tests/native/process/windowsconpty.fpas)
- [Foreground process group fixture](../../../../tests/native/process/foreground_group.fpas)
- [Interactive console fixture](../../../../tests/native/process/interactive_console.fpas)
- PBM reference images at [width 17](../../../../tests/native/numerics/mandelbrot-17.pbm) and [width 200](../../../../tests/native/numerics/mandelbrot-200.pbm)
- [C fixture](../../../../tests/bootstrap/foreign/fixture.c) and [foreign fixture tests](../../../../tests/native/ffi/foreign.fpas)
- [Compiler foundation test](../../../../tests/native/runtime/compiler_foundation.fpas)
- [Closure, resource, and ARC stress test](../../../../tests/native/runtime/lifetimes.fpas)
- [Panic cleanup test](../../../../tests/native/runtime/panic_cleanup.fpas)
- [Runtime stack trace test](../../../../tests/native/runtime/runtime_trace.fpas)
- [Result propagation cleanup test](../../../../tests/native/runtime/try_cleanup.fpas)
- [Escaping borrow rejection](../../../../tests/native/runtime/dangling.fpas)
- [Exclusive borrow path prefixes](../../../../tests/native/runtime/borrow_prefixes.fpas)
- [ARC with suspended borrows and the default threshold](../../../../tests/native/runtime/suspended_borrow_arc.fpas)
- [Application bindings for owner and borrow operations](../../../../tests/native/ffi/managed_bindings.fpas)
- [Embedded NUL rejection](../../../../tests/native/ffi/ffi_nul.fpas)
- [Mixed register and stack C calls](../../../../tests/native/ffi/calling_convention.fpas)
- [Independent tasks during a C call](../../../../tests/native/ffi/independent_tasks.fpas)
- [Standard argument and binary stdout test](../../../../tests/native/process/standard_output.fpas)
- [Binary standard stream relay](../../../../tests/native/process/standard_input.fpas)
- [Float64 arithmetic and conversions](../../../../tests/native/numerics/float64.fpas)
- [Float64 division by zero](../../../../tests/native/numerics/float64_divzero.fpas)
- [Float64 arithmetic overflow](../../../../tests/native/numerics/float64_overflow.fpas)
- [Fractional Float64 conversion failure](../../../../tests/native/numerics/float64_convert_fraction.fpas)
- [Out-of-range Float64 conversion failure](../../../../tests/native/numerics/float64_convert_range.fpas)
- [Floating-point formats and conversion failures](../../../../tests/native/numerics/floating_formats.fpas)
- [Decimal and float128 rounding boundaries](../../../../tests/native/numerics/numeric_rounding.fpas)
- [Numeric conformance program](../../../../tests/fpas/compiler/numerics.fpas)
- [Fieldless enum conformance program](../../../../tests/fpas/compiler/enums.fpas)
- [Generic routine conformance program](../../../../tests/fpas/compiler/generics.fpas)
- [Resource conformance program](../../../../tests/fpas/compiler/resources.fpas)
- [Owned array generation](../../../../tests/fpas/compiler/owned_array_factories.fpas)
- [Owned array construction failure](../../../../tests/fpas/runtime/owned-array-generate-failure.fpas)
- [Compound cleanup and displaced dictionary owners](../../../../tests/native/runtime/compound_cleanup.fpas)
- [Integer checks and array value semantics](../../../../tests/native/numerics/integers_arrays.fpas)
- [Wide integer arithmetic and overflow checks](../../../../tests/native/numerics/wide_integers.fpas)
- [FPAS Mandelbrot renderer](../../../../tests/native/numerics/mandelbrot.fpas)
