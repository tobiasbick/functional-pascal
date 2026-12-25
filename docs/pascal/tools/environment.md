# Inspect the SDK environment

Run `fpas env` in the same working directory as your build.
Check the compiler path, native target, selected roots and runtime archive.
Run `fpas --version` to compare executable fingerprints across machines.

## Select the source roots

FPAS checks the command option first, then the environment variable, then the directory beside the compiler.

| Directory | Option | Environment variable | Installed entry |
| --- | --- | --- | --- |
| Standard library | `--std-root DIR` | `FPAS_STD_ROOT` | `std/std.workspace` |
| Runtime | `--runtime-root DIR` | `FPAS_RUNTIME_ROOT` | `runtime/runtime.fpas` |

An empty environment variable selects the installed directory.
Relative paths start at the working directory. Use absolute paths when tools change directories.
FPAS follows symbolic links to `std.workspace` and `runtime.fpas`. Each link must resolve to a regular file.

To check the sources in a Linux checkout, run these commands from the repository root.

```sh
export FPAS_STD_ROOT="$PWD/src/fpas/std"
export FPAS_RUNTIME_ROOT="$PWD/src/fpas/runtime"
bin/fpas env --json
bin/fpas check fpas.workspace
```

In PowerShell, set `$env:FPAS_STD_ROOT = "$PWD/src/fpas/std"` and
`$env:FPAS_RUNTIME_ROOT = "$PWD/src/fpas/runtime"`. Run `.\bin\fpas.exe env --json`.

With a runtime override, builds and tests prepare a [runtime archive](../program-structure/build/runtime-archive.md#build-and-rebuild)
in the [runtime cache](../program-structure/cli/cache.md#runtime-unit-cache).
Use `--runtime-cache-dir DIR` to change the cache directory.
A standard-library override alone keeps the installed archive.

## Read the JSON report

Use `fpas env --json` for automation. Paths are absolute.

| Fields | Meaning |
| --- | --- |
| `version`, `positionEncoding` | Report schema version and diagnostic position encoding |
| `compiler`, `target` | Running executable and native target |
| `standardLibrary`, `runtimeRoot` | Selected source directories |
| `standardLibrarySetting`, `runtimeRootSetting` | Option, environment variable or `installed SDK` that selected each directory |
| `runtimeSource`, `runtimeArchive`, `runtimeCacheDirectory` | Runtime entry, selected archive path and cache directory |
| `diagnostics` | Problems with the selected source entries |

A missing `std.workspace` or `runtime.fpas` gives `FP1001` in phase `toolchain` and exit status 1.
The report gives the archive path even before a custom archive exists.
Use `fpas runtime build` to prepare that archive.

See [compiler invocation](../program-structure/cli/cli.md) and [SDK distribution](../program-structure/build/distribution.md).
