# Typed low-level units (`.fpasm`)

This proposal adds standalone typed low-level units (`.fpasm`) to the self-hosted FPAS compiler.
A `.fpasm` unit holds raw memory access, explicit SIMD kernels, and atomics without C libraries or inline assembly in `.fpas` files.

## Goal

Provide an explicit, flat, statically checked low-level unit format that coding agents and tool authors can write and maintain directly.
Import `.fpasm` units into `.fpas` code with standard `uses` aliases.
Preserve FPAS value semantics, ownership rules, automatic reference counting (ARC), and the finite floating-point rule at the boundary.

A `.fpasm` routine body is a typed SSA intermediate representation with virtual registers and x86-64 operations.
It is not an assembly language: the backend selects encodings, allocates registers, and builds frames.

| Area | Responsibility |
| --- | --- |
| [Language and type model](language.md) | Define unit headers, boundary types, the safety model, flat SSA blocks, the operation catalog, and feature variants. |
| [Frontend and verification](frontend.md) | Discover `.fpasm` units, parse declarations and blocks, check types, dominance, mutability, aliasing, and feature rules, and store unit cache records. |
| [Lowering and x86-64 backend](backend.md) | Lower checked routines to compiler IR, encode scalar, memory, atomic, and SIMD operations, and dispatch feature variants at run time. |
| [Tooling and SDK adoption](tooling.md) | Support `.fpasm` in `fpas fmt`, `fpas doc`, and `fpas query`, document the format, and accelerate measured SDK hotspots. |

## Relation to existing features

Two existing features cover part of the original motivation. `.fpasm` must not duplicate them.

| Need | Existing owner | Consequence for `.fpasm` |
| --- | --- | --- |
| Element-wise `float32` and `float64` loops | [Automatic loop vectorization](../../pascal/program-structure/compiler/native-vector-loops.md) | Keep these loops in `.fpas`. Extend the vectorizer before writing a `.fpasm` kernel for them. |
| Bit counts, rotates, byte swaps | [Std.Math.Bits](../../pascal/std/math/bits.md) | Lower these routines to single instructions in `.fpas` code (phase 0). |
| Wrapping integer arithmetic | [Std.Math.Integer](../../pascal/std/math/integer.md#explicit-overflow-handling) | Lower `WrappingAdd`, `WrappingSubtract`, and `WrappingMultiply` to single instructions (phase 0). |

`.fpasm` covers the remaining cases:

- Byte and integer SIMD: byte scans with lane masks, shuffles, saturating arithmetic, and integer vector arithmetic.
- Kernels with lane dependencies that the vectorizer rejects, such as PNG Paeth and Average row reconstruction.
- Unchecked raw memory access in measured inner loops.
- Atomics, memory fences, and spin-loop hints.

## Architectural principles

- **Standalone files only:** Keep all low-level code in `.fpasm` files. Do not add inline `asm` blocks, raw pointers, or SIMD types to `.fpas` files.
- **Safe operations stay in `.fpas`:** A safe low-level operation, such as a rotate or a wrapping add, belongs in a `Std` routine that the backend lowers to one instruction. `.fpasm` holds only operations that `.fpas` cannot express safely.
- **Zero C11 bootstrap codegen:** Implement `.fpasm` parsing, checking, and code generation only in the self-hosted FPAS compiler. See [Compiler bootstrap](../../pascal/program-structure/build/bootstrap.md).
- **Strict no-ARC boundary:** `.fpasm` routines accept only untraced scalars, `cpointer` values, and borrowed spans of flat scalar arrays. They cannot allocate on the FPAS heap, hold managed references, or call `.fpas` routines.
- **Explicit trust boundary:** Checked `span.*` access is the default. Unchecked `ptr.*` access is memory-unsafe, and the documentation states this. See [Safety model](language.md#safety-model).
- **Finite floats at the boundary:** Each `float32` or `float64` value that leaves a `.fpasm` routine is checked for finiteness. Intermediate values can be nonfinite.
- **No unguarded instructions:** Callers never select a CPU feature. The compiler dispatches [feature variants](language.md#feature-variants) at run time, so no call can execute an unsupported instruction.
- **Automatic platform ABI:** The backend assigns physical registers, stack frames, Windows shadow space, and callee-saved vector registers. The same `.fpasm` source builds for Windows and Linux on x86-64.
- **Frontend verification:** The semantic driver checks all `.fpasm` rules, so `fpas check` and `fpas build` report identical diagnostics.

## Control plane versus data plane

| Layer | File format | Responsibilities |
| --- | --- | --- |
| Control and structure plane | `.fpas` | Application orchestration (`Std.Ui.Mvu`), `record` and `enum` domain models, pattern matching, `result` and `try` error propagation, scoped resources (`using const`), tasks and actors, I/O, and allocation and ownership of flat data buffers. |
| Data and hardware plane | `.fpasm` | Byte and integer SIMD kernels, kernels with lane dependencies, unchecked inner loops over flat scalar arrays, and atomic synchronization. |

Follow three rules when you choose between `.fpas` and `.fpasm`:

1. **Keep branching domain logic in `.fpas`:** Do not rewrite state machines, AST passes, UI views, or protocol orchestration in `.fpasm`.
2. **Design data buffers as Struct-of-Arrays in `.fpas`:** Store bulk numeric or binary state in flat scalar arrays (`PosX: array of float32`, `Bytes: array of uint8`) in `.fpas` records. Pass these arrays to `.fpasm` routines for in-place processing.
3. **Measure first:** Write the `.fpas` version first. Add a `.fpasm` kernel only when a benchmark shows that the vectorizer and `Std` intrinsics cannot reach the required throughput.

## Scope

### Included

- Standalone `.fpasm` unit files imported with `uses Qualified.Name as Alias;`.
- Target selection with existing [`#if` target directives](../../pascal/language/basics/target-directives.md).
- Read-only (`array of T`) and exclusive mutable (`var array of T`) scalar array spans across the boundary, with a static and a run-time aliasing rule.
- Checked span access, unchecked typed pointer access, wrapping integer arithmetic, and bit operations with defined results for all inputs.
- Atomic memory operations, memory fences, and `cpu.pause`.
- 128-bit SSE2 vectors and 256-bit AVX2 vectors in compiler-dispatched feature variants.
- Leaf inlining of small `.fpasm` routines into `.fpas` callers and PC-table source locations for `.fpasm` traps.

### Excluded

- Inline assembly inside `.fpas` programs or units.
- `.fpasm` parsing, checking, or machine code emission in the C11 bootstrap compiler (`src/bootstrap/`).
- `.fpasm` imports in units of the compiler bootstrap graph (runtime and compiler-imported units).
- Direct manipulation of ARC reference counts, shadow frames, closures, strings, dictionaries, or recursive records.
- External assemblers (`nasm`, `masm`, `gas`) and third-party DLL dependencies.

### Deferred

- Direct Linux system calls (`linux.syscall0` through `linux.syscall6`). Add them when [static ELF linking](../runtime-gaps.md) needs a C-free system call path.
- `x86.cpuid` and `x86.rdtsc` as user operations. Feature variants cover CPU selection. Add `x86.rdtsc` when a profiler needs it.

## Bootstrap boundary

The C11 bootstrap compiler builds Stage 1 from `src/fpas/compiler/bootstrap.fpas`.
Stage 1 builds the native runtime archive, `std/std.fplib`, and the published `bin/fpas` executable.

- Add one diagnostic in [src/bootstrap/frontend/unit.c](../../../src/bootstrap/frontend/unit.c) that rejects `.fpasm` imports.
- Target directives cannot select between the bootstrap compiler and Stage 1, because both build for `x86_64`. Units in the bootstrap graph must not import `.fpasm` units.
- SDK units outside the bootstrap graph (such as `Std.Audio`, `Std.Graphics`, and `Std.Crypto`) can import `.fpasm` units.

## Portable fallback pattern

The compiler rejects a unit name that has both a `.fpas` and a `.fpasm` file.
A kernel with a portable fallback uses two units and a facade:

| File | Unit | Content |
| --- | --- | --- |
| `std/graphics/png/unfilter/x64.fpasm` | `Std.Graphics.Png.Unfilter.X64` | x86-64 kernel |
| `std/graphics/png/unfilter/portable.fpas` | `Std.Graphics.Png.Unfilter.Portable` | Reference implementation |
| `std/graphics/png/rows.fpas` | `Std.Graphics.Png.Rows` | Caller that selects one unit |

```pascal
#if target.arch = 'x86_64'
uses Std.Graphics.Png.Unfilter.X64 as Unfilter;
#else
uses Std.Graphics.Png.Unfilter.Portable as Unfilter;
#endif
```

Both units must export identical signatures.
The differential test in [tooling.md](tooling.md#first-sdk-bottleneck-targets) compares their outputs.

## Work order

| Phase | Deliverable | Completion check |
| --- | --- | --- |
| 0 | [Safe intrinsics in `.fpas`](backend.md#phase-0-safe-intrinsics-in-fpas) | `Std.Math.Bits` routines accept all unsigned integral types. `Std.Math.Bits` and `Integer.Wrapping*` calls lower to single instructions or fixed sequences in release builds. A SHA-256 benchmark shows the gain. |
| 1 | [Language surface](language.md) and [frontend verification](frontend.md) | `fpas check` and `fpas build` validate `.fpasm` units, cache interfaces, and report matching diagnostics for each rule. |
| 2 | [Scalar, memory, and atomic backend](backend.md#phase-2-scalars-memory-and-atomics) and the first SDK kernel | Native tests pass on Windows and Linux. PNG row reconstruction uses `.fpasm` with a measured speedup and a passing differential test. |
| 3 | [SIMD and feature variants](backend.md#phase-3-simd-and-feature-variants) | Vector register allocation preserves Windows `xmm6..xmm15`. Feature variants dispatch correctly under each `FPAS_SIMD` value. |
| 4 | [Tooling and documentation](tooling.md) | `fpas fmt`, `fpas doc`, and `fpas query` handle `.fpasm` units. The handbook pages exist. |

Evaluate the result after phase 2.
Continue with phase 3 only if the measured gain of phase 2 justifies the vector register work.
