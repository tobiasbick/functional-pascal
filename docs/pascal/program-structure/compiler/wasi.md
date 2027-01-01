# WASI commands

Use `fpas build --target wasi-wasm32 main.fpas` to create `main.wasm`.
Use `--release` for whole-program optimization.
Run the command with a WASI Preview 1 host that supports exceptions and tail calls.
For example, run `wasmtime run -W exceptions=y -W tail-call=y main.wasm`.
The SDK does not include an engine.

## Command interface

Instantiate a fresh module for each command. Call `_start()` once. It has no parameters or results.
The module exports only this function and `memory`. It has no automatic start section.
The [import table](../../../../src/fpas/compiler/compiler/backend/wasm/wasi/imports.fpas) selects reachable operations from `wasi_snapshot_preview1`.
The [entry point](../../../../src/fpas/compiler/compiler/backend/wasm/wasi/command.fpas) runs the program and waits for cleanup.
A successful command returns normally for status zero. For other statuses it calls `proc_exit`.
A runtime failure writes the diagnostic to standard error and selects status 1.

## Host services

- [Arguments and environment](../../../../src/fpas/runtime/native/runtime/wasi/vectors.fpas) use UTF-8. Arguments exclude the executable name.
  Pass individual variables with `--env NAME=value`. A missing name returns `NotFound`. Invalid text returns `InvalidText`.
- [Clocks and random bytes](../../../../src/fpas/runtime/native/runtime/wasi/services.fpas) use the host clocks and random source.
  A host error returns an FPAS error. The [result adapter](../../../../src/fpas/runtime/native/runtime/wasi/values.fpas) maps WASI error numbers to `IoError`.
- [Standard streams](../../../../src/fpas/runtime/native/runtime/wasi/streams.fpas) borrow descriptors 0, 1 and 2.
  A read can return fewer bytes than requested. An empty successful read indicates EOF.
  Use `WriteAll` to retry short writes. A write that makes no progress fails.
- [Path resolution](../../../../src/fpas/runtime/native/runtime/wasi/paths.fpas) selects the longest matching preopened directory.
  For example, `--dir .temp-data/guest::/data` grants access to an existing directory as `/data`.
  Use slash-separated paths. Empty components, backslashes and parent components are invalid.
  Without a matching preopen the program receives `AccessDenied`.
- [File handles](../../../../src/fpas/runtime/native/runtime/wasi/files.fpas) own descriptors until scope exit.
  Use `using const` for files and directories. [File controls](../../../../src/fpas/runtime/native/runtime/wasi/controls.fpas) preserve 64-bit sizes and offsets.
  [Metadata](../../../../src/fpas/runtime/native/runtime/wasi/metadata.fpas) includes the entry type, size and timestamps.
  [Whole-file operations](../../../../src/fpas/runtime/native/runtime/wasi/whole.fpas) read regular files up to their initial size and support creation, truncation and append.

## Verification

The [compiler tests](../../../../tests/fpas/compiler/conformance/build/wasmcommand.fpas) check import selection, output reuse and [`Printable` fields](../../../../tests/fpas/compiler/interpolation.fpas).
Build the following fixtures with `--target wasi-wasm32` in both modes.
Use the fixture name with the extension `.wasm` in one temporary directory.

| Fixture | Check |
| --- | --- |
| [command](../../../../tests/fpas/compiler/wasm/command.fpas) | The program checks a nested enum and array. Expect `-0.0` and a newline on stdout, `stderr` on stderr and status 37. Add an argument to trigger a panic and status 1. |
| [streams](../../../../tests/fpas/compiler/wasm/streams.fpas) | Supply binary input. Compare stdout with the input through EOF. |
| [services](../../../../tests/fpas/compiler/wasm/services.fpas) | Set `--env FPAS_TEST=Grüße` and check for status zero. |
| [files](../../../../tests/fpas/compiler/wasm/files.fpas) | Pass `denied` without preopens. Then mount an empty scratch directory as `/data` and run without arguments. Both runs must return zero. |
| [platform](../../../../tests/fpas/compiler/wasm/platform.fpas) | Alternate WASI and [freestanding](wasm.md) builds at one path. Expect status 42 or a return value of 42 from `fpas_main`. |

Run `node tests/native/wasm/host.mjs .temp-data/modules` with the directory that holds the modules.
The [host test](../../../../tests/native/wasm/host.mjs) injects short transfers and host errors. It checks the cleanup order and exit status.
