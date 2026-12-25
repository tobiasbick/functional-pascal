# Runtime support

Native executables embed the FPAS runtime. It provides
[numeric](../compiler/native-numerics.md),
[UTF-8](../../../../src/fpas/runtime/native/runtime/utf8.fpas), and OS services.
The [FPAS host session](native-execution.md#native-host-imports) validates
native I/O requests and owns OS handles.

The C bootstrap has its own numeric and UTF-8 helpers and checks the
host ABI layouts at build time. Its Windows tool entry points convert
command-line arguments to UTF-8 and use wide Windows APIs to open files.

See the [native compiler](../compiler/native-compiler.md) and [C imports](../../language/functions/c-imports.md).
See [native child processes](native-child-processes.md) for process groups and jobs.

## Content digests

The [FPAS filesystem runtime](native-execution.md#native-filesystem) reads
files in 64 KiB blocks to compute digests. The same FPAS routine computes
SHA-256 for file blocks and packed byte arrays. It uses AF_ALG on Linux and
BCrypt on Windows. If the OS provider cannot open a hash session, it uses
the FPAS software implementation.
See the [host signatures](../compiler/compiler-ir.md#content-digest-imports).
[Std.Crypto.Hash](../../std/crypto/hash.md) exposes the 32 digest bytes to applications.
[HMAC](../../std/crypto/hmac.md) reuses the software compression function for incremental SHA-256.
Each 104-byte snapshot contains the length, eight 32-bit chaining words and a partial block.
It contains no native pointers or provider handles.

- [Digest routine](../../../../src/fpas/runtime/native/runtime/host/digest.fpas)
- [OS digest providers](../../../../src/fpas/runtime/native/runtime/host/digestplatform.fpas)
- [Digest size](../../../../src/bootstrap/support/host/digest.h)

## Secure random bytes

[Std.Crypto.Random](../../std/crypto/random.md) uses the `crypto.random` host import.
The [native generator](../../../../src/fpas/runtime/native/runtime/host/random.fpas)
uses Linux `getrandom` with `GRND_NONBLOCK` and Windows `BCryptGenRandom` with
the system-preferred generator. Linux retries interrupted calls and completes
short reads. The host clears the packed buffer after conversion or failure.
Windows temporary file publication uses the same generator.

## Numeric support

The native toolchain computes binary floating-point and decimal values without
third-party numeric libraries. The x86-64 emitter uses SSE2 for `float64`
arithmetic and for the [`float32` fast path](../compiler/native-numerics.md#numeric-operations).
Software arithmetic represents the exact result as a ratio of unsigned integers
scaled by a power of 2 or 10. It rounds once to nearest with ties to even.

- Binary formats keep subnormal results and signed zeros. A result beyond the
  largest finite value is a range failure.
- `decimal` rounds to 34 digits with exponents from -6176 to 6111. The
  runtime stores the canonical form without trailing coefficient zeros.
- Arithmetic may round a tiny result to a signed zero. A conversion or
  literal that rounds a nonzero value to zero is a range failure.
- Literal text accepts `[+|-] digits [. digits] [(e|E) [+|-] digits]` with
  an adjusted exponent from -6500 to 6500.
- Assertion messages show binary values with 5, 9, 17, or 36 significant
  digits and `decimal` with 34. They use the scientific notation of the
  General Decimal Arithmetic specification, such as `1E+2` and `0.001`.

The [division test](../../../../tests/bootstrap/bignum_divide.c) checks that a
too-small quotient leaves the numerator unchanged.

## Source

- [support/host/catalog.c](../../../../src/bootstrap/support/host/catalog.c)
- [support/host/catalog.h](../../../../src/bootstrap/support/host/catalog.h)
- [support/host/catalog_shapes.h](../../../../src/bootstrap/support/host/catalog_shapes.h)
- [support/host/native.c](../../../../src/bootstrap/support/host/native.c)
- [support/host/native/response.h](../../../../src/bootstrap/support/host/native/response.h)
- [support/host/session.h](../../../../src/bootstrap/support/host/session.h)
- [support/numeric/arithmetic.c](../../../../src/bootstrap/support/numeric/arithmetic.c)
- [support/numeric/bignum.c](../../../../src/bootstrap/support/numeric/bignum.c)
- [support/numeric/bignum.h](../../../../src/bootstrap/support/numeric/bignum.h)
- [support/numeric/binary.c](../../../../src/bootstrap/support/numeric/binary.c)
- [support/numeric/conversion.c](../../../../src/bootstrap/support/numeric/conversion.c)
- [support/numeric/decimal.c](../../../../src/bootstrap/support/numeric/decimal.c)
- [support/numeric/integer.c](../../../../src/bootstrap/support/numeric/integer.c)
- [support/numeric/integer.h](../../../../src/bootstrap/support/numeric/integer.h)
- [support/numeric/integer_bits.c](../../../../src/bootstrap/support/numeric/integer_bits.c)
- [support/numeric/number.c](../../../../src/bootstrap/support/numeric/number.c)
- [support/numeric/number.h](../../../../src/bootstrap/support/numeric/number.h)
- [support/numeric/real.h](../../../../src/bootstrap/support/numeric/real.h)
- [support/numeric/rounding.c](../../../../src/bootstrap/support/numeric/rounding.c)
- [support/numeric/rounding.h](../../../../src/bootstrap/support/numeric/rounding.h)
- [support/platform/entry.c](../../../../src/bootstrap/support/platform/entry.c)
- [support/platform/entry.h](../../../../src/bootstrap/support/platform/entry.h)
- [support/platform/filesystem/file_io_posix.c](../../../../src/bootstrap/support/platform/filesystem/file_io_posix.c)
- [support/platform/filesystem/file_io_windows.c](../../../../src/bootstrap/support/platform/filesystem/file_io_windows.c)
- [support/platform/filesystem/files.h](../../../../src/bootstrap/support/platform/filesystem/files.h)
- [support/platform/filesystem/files_internal.h](../../../../src/bootstrap/support/platform/filesystem/files_internal.h)
- [support/platform/filesystem/files_posix_internal.h](../../../../src/bootstrap/support/platform/filesystem/files_posix_internal.h)
- [support/platform/filesystem/files_windows_internal.h](../../../../src/bootstrap/support/platform/filesystem/files_windows_internal.h)
- [support/platform/text/windows_text.c](../../../../src/bootstrap/support/platform/text/windows_text.c)
- [support/platform/text/windows_text.h](../../../../src/bootstrap/support/platform/text/windows_text.h)
- [support/text/utf8.c](../../../../src/bootstrap/support/text/utf8.c)
- [support/text/utf8.h](../../../../src/bootstrap/support/text/utf8.h)
