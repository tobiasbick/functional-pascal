# Verify FPASM units

Build the SDK in the repository. Run the native tests on x86-64 Windows and Linux.

```sh
bin/fpas test --filter Fpasm tests/native/native-tests.fpasproj
```

The [test project](../../../../tests/native/native-tests.fpasproj) runs the compiled programs and checks their output.
The [installed guide test](../../../../tests/native/toolchain/offlineguides.fpas) obtains both files of the introductory example from `fpas doc fpasm`.

## Check the source

| Test | What it checks |
| --- | --- |
| [Diagnostics](../../../../tests/native/fpasm/diagnostics.fpas) | Invalid units, signatures, control flow, registers, literals, operations and span access |
| [Calls](../../../../tests/native/fpasm/calls.fpas) | Overlapping arguments, helper calls, contracts and changes to a cached callee |
| [Tools](../../../../tests/native/fpasm/tooling.fpas) | Source selection, warm caches, semantic lint, duplicate units, source queries, API documentation, formatting and the C bootstrap diagnostic |

The [conformance harness](../../../../tests/fpas/compiler/conformance/harness.fpas) checks diagnostics on the same input for `check` and `build`.
The tests also check the source after caching or editing one of the files.
They change the parameter count, write permission, effects and body separately.
They also add a conflicting source after caching each of the two file types.
Use [FPASM diagnostics](fpasm.md#checking-and-tools) to identify the failed check.

The [SSA tests](../../../../tests/fpas/compiler/unit/scalarssa.fpas) reject incorrect machine word types, invalid vector roles and attempts to bypass bounds checks.
The [register allocation tests](../../../../tests/fpas/compiler/unit/ssaregalloc.fpas) check spill alignment and stack maps in all allocation modes.
They also check that a conversion and a subsequent arithmetic operation can share binary64 values in XMM registers.
The [conversion matrix](../../../../tests/native/fpasm/conversions.fpas) generates and runs each of the 100 numeric source and target pairs.
It checks zero and the bounds of the integer interval that both types can represent exactly.
It tests overflow, negative inputs for unsigned targets and fractional inputs for integer targets in separate processes.

## Run native code

The [execution tests](../../../../tests/native/fpasm/execution.fpas) build each caller with and without `--release`.
They run the caller with reference-count auditing and stress checks.
They also verify the code and source location for failing operations.
The [encoding tests](../../../../tests/native/fpasm/encoding.fpas) check the machine instructions in the release images.
They check the register extension bits for XMM15 and the saves and restores for XMM6 and XMM15 on Windows.

| Caller | Kernel and checks |
| --- | --- |
| [Words](../../../../tests/native/fixtures/fpasm/words.fpas) | Compare signed and unsigned 8 to 64-bit results with a bit-by-bit reference and 128-bit arithmetic. Check that a user routine of the same name keeps its own behavior. |
| [Scalars](../../../../tests/native/fixtures/fpasm/scalars.fpas) | Check [integer operations](../../../../tests/native/fixtures/fpasm/kernels/arithmetic.fpasm), [float operations](../../../../tests/native/fixtures/fpasm/kernels/floating.fpasm), ordered comparisons and nonfinite values at stores and returns. |
| [Conversions](../../../../tests/native/fixtures/fpasm/conversions.fpas) | Check [numeric casts](../../../../tests/native/fixtures/fpasm/kernels/conversions.fpasm) at the integer limits, halfway values, signed zero and subnormal values. Reject invalid conversions at the cast. |
| [Storage](../../../../tests/native/fixtures/fpasm/storage.fpas) | Call [local helpers](../../../../tests/native/fixtures/fpasm/kernels/storage.fpasm), retain snapshots and check direct and indirect calls. Test unaligned access, invalid indices, overlapping arguments and explicit traps. |
| [Ranges](../../../../tests/native/fixtures/fpasm/ranges.fpas) | Check [loop guards](../../../../tests/native/fixtures/fpasm/kernels/ranges.fpasm), including a short vector tail, an unsigned subtraction that wraps and the largest index. |
| [Vectors](../../../../tests/native/fixtures/fpasm/vectors.fpas) | Keep 18 [packed values](../../../../tests/native/fixtures/fpasm/kernels/vectors.fpasm) live across a branch and a helper that also uses vector registers. Check spills, cyclic block arguments, selection and packed byte operations. |

After a rejected scalar, vector or float store, a release procedure inspects the destination.
It reads the original binding after the borrow ends and reports success only if all values are intact.
The vector test leaves room for 15 of the 16 bytes.

The storage test passes a temporary array to a loop without a return edge.
The first out-of-range load must report its source line with the runtime count audit active.
The test also writes to one 256 KiB array 128 times.
It checks that managed and native live bytes return to zero.
For release code, it also checks that the writes allocate less than 4 MiB in total.
A full copy at each call would need more than 32 MiB.

## Compare SDK routines

- The [byte search checks](../../../../benchmarks/fpasm/bytescan/checks.fpas) compare portable FPAS, scalar FPASM and SSE2.
  They cover every position for lengths 0 to 65, repeated matches, a large miss and 512 random inputs with seed `1592594996`.
- The [delimiter test](../../../../tests/native/fpasm/scan.fpas) runs the [same caller](../../../../tests/native/fixtures/fpasm/delimiters.fpas) against the portable unit and [Std.Bytes.Scan](../../std/bytes/scan.md).
  The inputs include repeated delimiters, identical search bytes and starts outside the buffer.
- The [library tests](../../../../tests/native/fpasm/library.fpas) compile each pair of internal units with local names.
  The [PNG caller](../../../../tests/native/fixtures/fpasm/filters.fpas) compares all five filters and checks that bytes outside the row stay unchanged.
  The [audio caller](../../../../tests/native/fixtures/fpasm/audio.fpas) checks four PCM widths, shared output arrays, signed zero, gain changes and the clipping count.

See [FPASM benchmarks](fpasm-benchmarks.md) to measure the same workloads.
