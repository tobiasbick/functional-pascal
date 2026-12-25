# Dynamic C library loader

The compiler emits a zeroed, writable address slot for each dynamic C symbol.
On the first call or read, the FPAS loader opens the first available file in the import's
candidate list and resolves the symbol. Generated code saves the result in
the address slot. Calls to the same import reuse that address.

The runtime keeps one handle per library declaration until process shutdown.
Linux uses `dlopen` with `RTLD_NOW` and resolves symbols with `dlsym`.
Windows converts each UTF-8 path to UTF-16 and uses `LoadLibraryW` and
`GetProcAddress`. A missing candidate or symbol reports `FP5203`.
`C.Available` uses the same loader and stops at a null address for absent symbols.
`C.Open` gets its own loader reference and closes it when the library resource
leaves scope.

The runtime releases scoped owners before the loader closes the libraries.
The loader closes every handle in reverse order of loading and frees its list.
If a close fails during successful program termination, the process exits with status 1.
See [calling C libraries](../../language/functions/c-imports.md) for the application API.

## Load-time math imports

The native compiler binds the scalar imports of `Std.Math` and the sign-copy operation used by float formatting through the OS loader for CPU work.
It checks the SDK library name, the target file, the symbol, and the complete C signature.
The signatures include the integer result of `ilogb`, the integer exponent of `ldexp` (Windows `_scalb`), and the three arguments of `fma`.
Each call uses the platform calling convention and checks floating-point results for finiteness.
Application-declared imports use the dynamic loader.

[Worker math eligibility](../../../../src/fpas/compiler/compiler/ssa/program.fpas) ·
[Platform import selection](../../../../src/fpas/compiler/compiler/backend/code/platform.fpas) ·
[Application C call lowering](../../../../src/fpas/compiler/compiler/backend/x64/machine/foreign.fpas)

## Source

- [FPAS loader](../../../../src/fpas/runtime/native/runtime/libraries.fpas)
- [Operating system bindings](../../../../src/fpas/runtime/native/runtime/libraries/platform.fpas)
- [Managed C loader operations](../../../../src/fpas/runtime/native/runtime/abi/process.fpas)
- [FPAS runtime entry points](../runtime/runtime-abi.md)
- [Dynamic C call lowering](../../../../src/bootstrap/codegen/x64/foreign.c)
- [Load-time C call lowering](../../../../src/bootstrap/codegen/x64/raw_call.c)
- [ELF writer](../../../../src/bootstrap/codegen/elf/writer.c)
- [PE32+ writer](../../../../src/bootstrap/codegen/pe/writer.c)
- [Loader and SDK tests](../../../../tests/native/toolchain/toolchain.fpas)
- [C import diagnostic fixture](../../../../tests/native/ffi/ffi_nul.fpas)
