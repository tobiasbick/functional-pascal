# Inspect and clean build caches

Each local cache directory trims itself automatically during cache writes.
Command-line options always override environment variables, which override manifest and built-in defaults.

| Global option | Environment variable | Default | Meaning |
| --- | --- | --- | --- |
| `--cache-max-mb MB` | `FPAS_CACHE_MAX_MB` | `512` | Maximum size of one local cache in MiB. `0` disables persistent caching. |
| `--cache-max-age-days DAYS` | `FPAS_CACHE_MAX_AGE_DAYS` | `14` | Maximum unused age of cached entries in days. `0` disables age expiry. |
| `--cache-gc MODE` | `FPAS_CACHE_GC` | `on` | Enable (`on`) or disable (`off`) automatic garbage collection. |
| `--cache-dir DIR` | `FPAS_CACHE_DIR` | `.build/` or manifest `cacheDir` | Override the local cache directory for this invocation. |
| `--runtime-cache-dir DIR` | — | `cache/runtime` beside the compiler | Select the directory for custom runtime archives and checked runtime units. |

Use `fpas cache show` and `fpas cache clear` to inspect or clean local caches without interactive prompts.

```sh
bin/fpas cache show
bin/fpas cache show --recursive --sort size --limit 25
bin/fpas cache show --kind unit --json fpas.workspace
bin/fpas cache show --kind run app.fpasproj
bin/fpas cache clear --dry-run --recursive .
bin/fpas cache clear --expired fpas.workspace
bin/fpas cache clear --kind build --json app.fpasproj
```

- `fpas cache show [INPUT]` reports cache usage, effective policy values and their origins (`cli`, `env`, `manifest`, or `default`), counts by artifact kind, and sorted entries (`--sort size|age|name`, `--kind`, `--limit`, `--cursor`).
- `fpas cache clear [INPUT]` removes cache records and stale temporary directories.
  Add `--dry-run` to preview changes or `--expired` to run a policy sweep immediately.
- Add `--recursive` when `INPUT` is a directory (default `.`) to inspect or clear local `.build` directories below it. Use recursive mode without `--cache-dir`.
- With `--json`, a successful `show` writes one `fpas-cache-show` document
  with paging fields (`totalCount`, `truncated`, `snapshotId`, `nextCursor`).
  A successful `clear` writes one `fpas-cache-clear` document.
- The `tests` kind covers saved test builds and the failure history used by
  [`fpas test --rerun-failed`](testing.md#rerun-failures).
- Exit status `0` indicates success, including an absent or empty cache.
  Exit status `1` indicates that the operation failed. Exit status `2`
  indicates invalid arguments or invalid effective environment variables.

`show --limit N` accepts 1 through 1000 entries and defaults to 100. Use
`--json` to continue with `--cursor`. Keep the same input, kind, and sort
order. A cursor that does not match the selectors returns `invalid` with exit
status `2`. When the snapshot changes, `stale_cursor` returns exit status `1`.
Start again without the cursor.

See [cache selection](../projects/projects.md#cache-directory) and the [cache command](../../../../src/fpas/compiler/compiler/cli/commands/cache.fpas).

## Incremental builds

`build` first checks whether it can reuse the complete executable. If the
output or an input changed, it consults the same [unit cache](../build/compiler-source.md#unit-cache)
as [`check`](checking.md). Both commands must use the same cache directory.
When the build mode changes, FPAS rebuilds the executable and replaces its saved record.
Development builds can reuse [unit objects](../build/unit-objects.md) from local `.fpunit` packages or `std/std.fplib`.
Release builds (`--release`) optimize across reachable routines.

A native development build of a program project keeps the executable in its `.build` record if the record fits in the cache budget and the 128 MiB entry limit.
FPAS reads only the receipt when the output exists. If the output is missing, FPAS checks the inputs, toolchain, build settings, destination, owner and image digest before it restores the executable.
The build reports `target.reused` after a successful restore. A missing or damaged record causes a normal build.
Standalone source files, test projects, release builds and WebAssembly builds keep only the receipt.
A cache sweep can remove the record when its output is missing.

After a routine body changes, FPAS checks the edited unit and can reuse
the checked bodies of its callers. A changed public interface invalidates
dependent units. A change to a transitive import invalidates saved return facts and
generic validation results, even if the public interface stays the same.
FPAS propagates effects across the current program.

FPAS reads the standard-library project graph, checked interfaces, deferred bodies, and development-mode native code from `std/std.fplib` when the target, compiler, SDK, and source fingerprints match.
Missing or corrupt entries trigger a fresh check.

When a project uses the [embedded SDK index](../build/unit-format.md#validation-and-loading), the build record includes the length and SHA-256 of the entire archive.
FPAS uses the bytes it read for the index to compute this fingerprint.
All targets in the project share the fingerprint.
Before FPAS publishes an executable, it verifies the inputs again. A change to the archive stops publication.

The `.stat-cache` file stores fingerprints for stable files. FPAS checks the file identity, size, modification time and change time before reuse.
It checks these fields before and after the archive read.
If the timestamps are too recent or a field is missing, FPAS verifies the file contents again.

If parsing, unit resolution or declaration registration reports an error, FPAS skips body reuse and cache writes for that unit.
This keeps the diagnostics for the current imports and source text.
FPAS can still reuse errors from signature and body checks when the source and imported interfaces match.

Run `fpas build --progress=jsonl app.fpasproj` to see which files report
`check` or `reuse`. A `target.reused` event means FPAS reused the executable.
Writing unit entries costs time on a cold build. For a one-off build,
`fpas --cache-max-mb 0 build app.fpasproj` disables persistent caching.

## Native unit packages

FPAS stores each cached local unit as one `.fpunit` package inside the active project cache directory.
Each `.fpunit` holds the checked interface, deferred body, and development-mode native code.
FPAS keeps the encoded body from the same package as the interface. It decodes the body on first use.
If another build removes or replaces the file, the active compilation can still use the checked unit.
If a later compilation finds no matching body, it checks the source again.

| Setting | Cache directory |
| --- | --- |
| `--cache-dir DIR` or `FPAS_CACHE_DIR` | `DIR` |
| Manifest `cacheDir` | `<cacheDir>` |
| Default | `.build` beside the source or manifest |

`fpas cache show --kind unit` and `fpas cache clear --kind unit` inspect and remove `.fpunit` files directly.
Automatic garbage collection applies the size and age limits to each local cache directory.
FPAS checks whether a sweep is due at most once per directory in each process.

## Runtime unit cache

When the CLI rebuilds a runtime archive, it can reuse checked runtime units.
A relative `--runtime-cache-dir` resolves from the working directory. `fpas env` reports its absolute path.
A custom [runtime archive](../build/runtime-archive.md) records the inputs needed to validate it across application and test builds.

Use the project cache commands with `--cache-dir` to inspect or clear this
directory. The example uses the default runtime cache in a local SDK.

```sh
bin/fpas cache show --cache-dir bin/cache/runtime --kind unit
```
