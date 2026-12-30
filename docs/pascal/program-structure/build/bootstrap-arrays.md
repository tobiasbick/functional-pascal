# Array updates in Stage 1

The [C11 emitter](snapshot.md#generator) applies the SSA simplification and exclusive ownership passes to each routine.
The emitter uses the same FPAS runtime for packed arrays, indexing and updates as the native compiler.
An update may reuse storage only when no other reader needs the previous value.

## Verification

The [array tests](../../../../tests/bootstrap/arrays/updates.fpas) run Stage 1 and the published compiler.
They check [repeated writes, snapshots, borrows and invalid indices](../../../../tests/bootstrap/arrays/update.fpas).
They also check [packed storage](../../../../tests/bootstrap/arrays/packed.fpas).
Separate tests override [indexed reads](../../../../tests/native/numerics/ssa_bounds_override.fpas) and [indexed writes](../../../../tests/bootstrap/arrays/override.fpas).
The allocation test uses two passes over 8,192 bytes.
Copying the array on each write allocates at least 128 MiB.
The test requires less than 1 MiB and checks for live allocations after cleanup.

Run the [bootstrap tests](bootstrap.md#verification-entry-points) and [distribution verification](distribution.md#verification) on each platform.
For comparisons between compilers, keep the same working directory.
Use the relative project path `src/fpas/compiler/fpas.fpasproj` from the bootstrap command.
An absolute project argument can change the image.
The [owner identifier](../compiler/native-compiler.md) also depends on the source directory.
Compare complete files, including that identifier.

## Chunk benchmark

The [benchmark](../../../../benchmarks/bootstrap/chunks.fpas) reproduces the byte loop in `JoinChunks`.
Its [project](../../../../benchmarks/bootstrap/chunks.fpasproj) includes a [monotonic clock](../../../../benchmarks/bootstrap/timer.fpas) that both compilers support.
Without arguments, the benchmark checks lengths 0, 1, 4,095, 4,096 and 4,097.
It also checks uneven groups of 127 bytes.
A CSV output path enables seven trials after one warm-up per case.
The payload doubles from 8,192 to 131,072 bytes.
Each size uses one chunk, two unequal chunks and chunks of up to 257 bytes.
The benchmark times only the joins and their loop.
For one chunk, it divides the time for 1,024 calls by 1,024 to resolve intervals below one clock tick.
The benchmark compares every result with an independent byte sequence.

After a full bootstrap, run these commands from the repository root.
Choose unused output names.

### Windows

```powershell
New-Item .temp-data/boot -ItemType Directory -Force
.bootstrap/build/windows/runtime/Release/stage1.exe --std-root src/fpas/std build --release benchmarks/bootstrap/chunks.fpasproj .temp-data/boot/chunks-stage1.exe
bin/fpas.exe build --release benchmarks/bootstrap/chunks.fpasproj .temp-data/boot/chunks-release.exe
.temp-data/boot/chunks-stage1.exe .temp-data/boot/chunks-stage1.csv
.temp-data/boot/chunks-release.exe .temp-data/boot/chunks-release.csv
```

### Linux and WSL

```sh
mkdir -p .temp-data/boot
.bootstrap/build/linux/runtime/Release/stage1 --std-root src/fpas/std build --release benchmarks/bootstrap/chunks.fpasproj .temp-data/boot/chunks-stage1
bin/fpas build --release benchmarks/bootstrap/chunks.fpasproj .temp-data/boot/chunks-release
.temp-data/boot/chunks-stage1 .temp-data/boot/chunks-stage1.csv
.temp-data/boot/chunks-release .temp-data/boot/chunks-release.csv
```
