# SSA lowering, register allocation, and x86-64 emission

This plan covers how checked `.fpasm` units lower into `Compiler.Ssa.Program.Module` and compile to x86-64 machine code on Windows and Linux.
It also covers phase 0, which lowers safe `Std` routines to single instructions.
Return to the [`.fpasm` overview](README.md) for architectural goals and phase ordering.

## Phase 0: Safe intrinsics in `.fpas`

Phase 0 needs no `.fpasm` support.
It moves safe bit and wrapping operations to single instructions in ordinary `.fpas` code.

1. Make the routines of [Std.Math.Bits](../../pascal/std/math/bits.md) generic over the unsigned integral types `uint8` through `uint64`, as [Std.Math.Integer](../../pascal/std/math/integer.md) does. SHA-256 needs 32-bit rotates.
2. Add `Compiler.Ssa.Passes.Intrinsics`. In release builds, it replaces calls to `Std.Math.Bits` routines and to `Integer.WrappingAdd`, `Integer.WrappingSubtract`, and `Integer.WrappingMultiply` with dedicated SSA opcodes.
3. Encode the opcodes in `Compiler.Backend.X64.Machine.Bits`. Use the [bit operation encodings](#bit-operation-encodings) below.
4. Keep the `.fpas` bodies of the routines. Debug builds and the bootstrap compiler use them.

Completion check: a SHA-256 benchmark in `benchmarks/std/` shows the gain, and the `Std.Math.Bits` tests pass in debug and release builds.

## Why lower through `Compiler.Ssa.Program.Module`

Lowering `.fpasm` routines into [Compiler.Ssa.Program.Module](../../../src/fpas/compiler/compiler/ssa/program.fpas) gives `.fpasm` four existing backend capabilities:

1. **Leaf inlining:** Small baseline routines inline into `.fpas` callers through [inline.fpas](../../../src/fpas/compiler/compiler/ssa/passes/inline.fpas). Variant sets do not inline, because dispatch happens at run time.
2. **Unit objects and archives:** Compiled routines store relocatable code in `.fpunit` development caches and `std/std.fplib`.
3. **PC tables and stack traces:** A `trap`, a failed span check, or a nonfinite float exit emits a cold stub. [pctable.fpas](../../../src/fpas/compiler/compiler/backend/x64/pctable.fpas) maps its code offset to the `.fpasm` file and line.
4. **Dead-code elimination:** Unreferenced routines drop out during reachability selection.

Report any broken invariant after semantic checking as `FP9001`.

## Array boundary

At an `.fpas` call site to a `.fpasm` routine:

- **Read-only array parameter (`Src: array of T`):** The caller keeps `Src` rooted across the call. The callee does no ARC retain or release. `span.len` and `span.ptr` read the length and payload address from the FPAS array header layout.
- **Mutable array parameter (`var Dst: array of T`):** The [exclusive-value pass](../../pascal/program-structure/compiler/native-backend.md#exclusive-values) ([exclusive.fpas](../../../src/fpas/compiler/compiler/ssa/passes/exclusive.fpas)) makes `Dst` exclusive before the call. It copies the buffer only if the reference count exceeds one.
- **Run-time aliasing check:** After the exclusive pass, the caller compares the payload pointer of each `var` argument with every other array argument. On a match, it copies the `var` buffer. The check is omitted when the call has only one array argument.
- **No shadow frame on leaf kernels:** `.fpasm` routines hold zero managed roots. Call-free routines without cold stubs skip shadow-frame linking. Routines with cold stubs use frame pointers so that PC-table unwinding finds the source line.

## Checked access and float exits

- `span.load<T>` and `span.store<T>` compare `%i + lanes` with the span length, with an overflow check on the addition. A failed check jumps to a cold bounds stub.
- A float `return` tests the exponent bits of the value. If all exponent bits are set, the value is nonfinite and control jumps to an `FP5101` stub.
- A float vector store checks all lanes with one compare and one `MOVMSKPS` or `MOVMSKPD`. Reuse the lane check of [vectorloop.fpas](../../../src/fpas/compiler/compiler/backend/x64/machine/vectorloop.fpas).

## Phase 2: Scalars, memory, and atomics

Extend SSA opcodes, [Machine.Model](../../../src/fpas/compiler/compiler/backend/machine/model.fpas), and the x86-64 encoder ([encoding.fpas](../../../src/fpas/compiler/compiler/backend/x64/encoding.fpas), [emit.fpas](../../../src/fpas/compiler/compiler/backend/x64/machine/emit.fpas)) in separate units:

| Unit | Responsibility |
| --- | --- |
| `Compiler.Lowering.Fpasm` | Translate checked `Compiler.Syntax.Fpasm.Model` blocks and instructions into `Compiler.Ssa.Program.Routine` graphs. |
| `Compiler.Backend.X64.Machine.Bits` | Shared with phase 0. Encode wrapping `add`, `sub`, and `imul`, widening `mul` and `imul` (`rdx:rax`), bit operations, and `cmovcc` for `select`. |
| `Compiler.Backend.X64.Machine.RawMemory` | Encode scaled indexed loads and stores (`[base + index * scale]`) for 8-, 16-, 32-, and 64-bit scalars, and checked span access. |
| `Compiler.Backend.X64.Machine.Atomics` | Encode plain `mov` for acquire loads and release stores (x86-64 TSO), `mfence`, `pause` (`F3 90`), `lock xchg`, `lock xadd`, and `lock cmpxchg` (`rax` holds the expected value). |

### Bit operation encodings

The semantics of each bit operation are the same in every routine.
The backend selects the encoding from the feature list of the routine:

| Operation | Baseline encoding | Feature encoding |
| --- | --- | --- |
| `popcnt` | SWAR sequence (shift, mask, add, multiply) | `POPCNT` with `popcnt` |
| `lzcnt` | `BSR`, then a zero test that returns the bit width | `LZCNT` with `lzcnt` |
| `tzcnt` | `BSF`, then a zero test that returns the bit width | `TZCNT` with `bmi1` |
| `bswap`, `rotl`, `rotr` | `BSWAP`, `ROL`, `ROR` (baseline) | Same |

Phase 0 intrinsics in `.fpas` code use the baseline encodings.

## Phase 3: SIMD and feature variants

### Vector storage and register allocation

Extend [regalloc.fpas](../../../src/fpas/compiler/compiler/ssa/allocation/regalloc.fpas) and frame layout for 128-bit (`xmm0..xmm15`) and 256-bit (`ymm0..ymm15`) values:

1. **Register class:** Track vector widths (`StorageV128` with 16 bytes, `StorageV256` with 32 bytes) next to general-purpose registers.
2. **Spill slots:** Align spill slots to 16 bytes for 128-bit vectors. Use unaligned 32-byte spills (`vmovdqu`) for 256-bit vectors.
3. **Platform ABI:**
   - On Linux System V AMD64, `xmm0..xmm15` and `ymm0..ymm15` are caller-saved.
   - On Windows x64, the low 128 bits of `xmm6..xmm15` are callee-saved. If a routine allocates any of these registers, the prologue and epilogue save and restore them.
4. **AVX-to-SSE transitions:** In an `avx2` variant, emit `vzeroupper` (`C5 F8 77`) before every `ret`, external call, and cold stub transfer.

### SIMD encoder

[vectorloop.fpas](../../../src/fpas/compiler/compiler/backend/x64/machine/vectorloop.fpas) already contains SSE2 and VEX encodings.
Move them into a shared `Compiler.Backend.X64.Encoding.Vector` unit in the same change.
`vectorloop.fpas` and the new `Compiler.Backend.X64.Machine.Simd` unit both use it.

- **128-bit SSE2 baseline:** `movups` and `movdqu`, `movaps` and `movdqa`, `pshufd`, `addps` through `maxps`, `addpd` through `maxpd`, `paddb` through `paddq`, `psubb` through `psubq`, `paddusb`, `pavgb`, `pand`, `por`, `pxor`, `pandn`, `pcmpeqb`, `pcmpeqd`, `pcmpgtd`, `pmovmskb`, and horizontal reductions.
- **256-bit AVX2 and FMA:** 3-operand VEX encodings (`vaddps`, `vmulps`, `vfmadd231ps`, `vpaddb` through `vpaddq`, `vpcmpeqb`, `vpmovmskb`, `vpshufb`, `vperm2i128`, `vbroadcastss`).

### Variant dispatch

The vectorizer caches CPU features in `TaskStateSimd` (see [Runtime CPU selection](../../pascal/program-structure/compiler/native-vector-loops.md#runtime-cpu-selection)).
Extend this detection with `FMA` (leaf 1), `POPCNT` (leaf 1), `BMI1` (leaf 7), and `LZCNT` (leaf `0x80000001`).

For each variant set, the compiler emits one dispatch routine with the public name:

1. Read the cached feature bits. On the first call, run the detection.
2. Select the first variant, in declaration order, whose feature list is a subset of the detected features.
3. Fall back to the baseline routine.
4. Tail-jump to the selected routine.

`FPAS_SIMD=sse2` and `FPAS_SIMD=scalar` restrict the detected features to the baseline, so tests can force the baseline routine.

## Verification tests

- **Bit encodings:** Compare baseline and feature encodings of `popcnt`, `lzcnt`, and `tzcnt` for 0, 1, the maximum value, and random values.
- **Checked access:** A `span.load<v16u8>` that reads one element past the end traps with the `.fpasm` line. A load that ends at the last element succeeds.
- **Float exits:** A routine that returns `f32.div 1.0, 0.0` traps with `FP5101`. A routine with a nonfinite intermediate value and a finite result succeeds.
- **Aliasing:** Pass two `.fpas` bindings that share one buffer to a `var` and a value array parameter. Verify that the value argument keeps its original elements.
- **Copy-on-write:** Hold `const Copy := Original;` for a `float32` array, pass `var Modified := Original;` to a mutating routine, and verify that `Copy` keeps the original elements.
- **ABI torture:** Use all of `xmm0..xmm15` in a `.fpasm` routine called from an `.fpas` float loop on Windows x64. Verify that the caller values in `xmm6..xmm15` stay bit-identical.
- **Register pressure:** Keep 20 live `v4f32` and `v8f32` values across branches and loops to force vector spills and parallel edge moves.
- **Dispatch:** Run each variant-set test under unset `FPAS_SIMD` and under `FPAS_SIMD=sse2`. Verify identical results.
- **Trap locations:** Trigger `trap 'bounds'` in development and `--release` builds. Verify that the diagnostic reports the `.fpasm` path and line.
