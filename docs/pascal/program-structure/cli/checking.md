# Check sources and projects

```sh
bin/fpas check main.fpas
bin/fpas check --stdin --json < main.fpas
bin/fpas check --stdin --file main.fpas --json < main.fpas
bin/fpas check app.fpasproj --stdin --file main.fpas --json < main.fpas
bin/fpas check path/to/project.fpasproj
bin/fpas check --json fpas.workspace
bin/fpas check --project app fpas.workspace
bin/fpas check --fix --dry-run --json main.fpas
bin/fpas check --fix --json main.fpas
bin/fpas check --help
```

Use `check` for source diagnostics and unit resolution. Use `--stdin` to analyze source text from standard input without writing a temporary file. Pass `--file PATH` to set the logical path for imports, project membership, and diagnostics. A project or workspace context requires `--file` with `--stdin`. Without `--file` or an input path, FPAS uses `<stdin>`. You cannot combine `--stdin` with `--fix` or `--index`. Both `check` and `build` report
[`FP3040` for an unused function result](../../tools/corrections.md#use-the-return-value).
Run `build` to verify code generation and linking.

A project check follows its manifest and checks the entry program, listed units or test
programs according to the project kind. It skips machine-code emission, writes
no executables, and runs no program or test.

## Project checks

`check` shares a source snapshot and semantic model across all selected
projects. Each reached source is parsed and checked once per invocation.
Workspace projects appear in manifest order. If a selected dependency fails,
the workspace reports its dependents as blocked and continues checking other
projects. The report also validates unique workspace output paths.

With `--json`, `projects` lists each project's result.

| Field | Value |
| --- | --- |
| `project` | Project manifest path. |
| `status` | `ok`, `failed`, or `blocked`. |
| `source` | `checked` for an `ok` or `failed` result. |
| `blockedBy` | Selected dependencies that blocked this project. Each dependency appears once, even if several reference paths reach it. |

The command exits with status 1 if any project fails or is blocked.
Use `--progress=jsonl` to observe `project.started` and
`check.project.blocked` on stderr.

`check --index` accepts a project or workspace with the default diagnostic
limit of 8 and a positive cache budget. Use it without `--fix`. Check builds
the semantic index in memory from newly checked or cached units.

Check uses the [configured compiler cache](../projects/projects.md#cache-directory) for
syntax trees and checked units. Source and interface fingerprints determine
which units can be reused. If a routine body changes while its public interface
stays the same, importing units reuse their checked data. Workspace-wide checks
still account for effects and control-flow changes. Use `--cache-max-mb 0` for
an uncached run.

See the [project check command](../../../../src/fpas/compiler/compiler/cli/commands/projectcheck.fpas)
and the [shared compiler analysis](../build/compiler-source.md#analysis).

## Applying diagnostic corrections

`check --fix` uses a fresh check of the selected sources to collect edits.
`check --fix --dry-run` shows one batch of machine-applicable edits and keeps
the sources untouched. Run `check --fix` to check the edited sources in memory
and apply the batch. The diagnostic limit still applies. Another invocation
can offer further edits when a later error becomes reachable. In text mode,
the command writes edit previews and application counts to stdout.

For a source file, the batch covers that file. For a project or workspace,
it covers sources owned by projects explicitly selected in the input. A
dependency-only project or a standard unit can still appear in the diagnostics.
The compiler validates the byte ranges and checks each file against the bytes
read during analysis before replacing it. Each replacement is atomic.

With `--json`, the top-level `fixes` field reports the `mode`
(`"preview"` or `"apply"`), the number of edits `applied`, and whether a
second check ran (`rechecked`). A preview includes an `edits` array in the
same byte-offset format as diagnostic edits, plus `planId` and `files` in the
unified edit plan format accepted by `fpas edit --plan` and
`fpas refactor apply --plan`. After applying edits,
`diagnostics` describes the checked result. A preview exits with status `1`
if the input has diagnostics. An apply exits with status `0` when the final
check succeeds and `1` when diagnostics remain or a correction fails.
The compiler stages the batch and checks its inputs again before publication.
If a replacement fails, it attempts to restore the originals. The failed batch reports
zero committed edits and identifies retained backup paths if restoration fails.
