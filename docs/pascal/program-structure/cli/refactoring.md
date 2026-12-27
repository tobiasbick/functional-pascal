# Checked refactoring

Use `fpas refactor rename` to prepare a change and `fpas refactor apply` to write it.
Use [checked source queries](source-queries.md) to locate a declaration first.
Use [declaration changes](transformations.md) for signatures, callers, imports, and checked edit plans.

## Previewing a rename

```sh
bin/fpas refactor rename fpas.workspace --symbol Demo.Read --new-name Calculate
bin/fpas refactor rename app.fpasproj --file main.fpas --line 12 --column 17 --new-name Calculate
bin/fpas refactor rename app.fpasproj --file main.fpas --offset 120 --new-name Calculate
```

`refactor rename` selects a routine or a `const`, `var`, or `using const`
binding by `--symbol` (with optional `--file`), by `--file`, `--line`, and
`--column`, or by `--file` and zero-based `--offset`. Pass a program source,
`.fpasproj`, or `.workspace` as the context. Lines and UTF-8 byte columns start
at one. The command returns one JSON object and leaves the source files
untouched.

A rename of an [FPASM routine](../compiler/fpasm.md#cpu-variants) updates the baseline, every variant heading and the calls together.
The compiler checks the context before and after the proposed edits in memory.
It compares the resolved references across both checks and verifies that the
original inputs still match the files on disk. A successful result contains
`definition`, `newName`, `rechecked: true`, `coverage.files`, `edits` with
`file`, `startByte`, `endByte`, `expectedText`, and `newText`, and the unified
`planId` and `files` entries (with `beforeHash`, `afterHash`, and `diff`). Byte
offsets start at zero and end exclusively. An empty `edits` array means the
checked occurrences already use the requested spelling.

The plan covers checked identifier uses in the selected sources. Edits are
eligible in the input program or the projects explicitly selected by the
context. Select a workspace with both the library and its consumers to plan a
rename across project boundaries. The report includes the rename recipe and
fingerprints of the checked inputs under `plan`.

| `status` | Exit | Meaning |
| --- | --- | --- |
| `ok` | 0 | The proposed edit plan passed the check. |
| `compile_error` | 1 | The original input failed to check. Read `diagnostics`. |
| `validation_failed` | 1 | The proposed name caused compiler errors or changed symbol bindings. |
| `read_only` | 1 | An affected source is outside the selected projects. |
| `unsupported_target` | 1 | The declaration is outside the supported kinds, such as a parameter. |
| `ambiguous` | 1 | Multiple declarations match `--symbol`. Read `matches` to pick a qualified name or add `--file`. |
| `not_found`, `file_not_analyzed`, `source_changed` | 1 | The checked selection is unavailable. |
| `invalid_position`, `usage_error` | 2 | Correct the source position or command arguments. |

## Applying a rename

```sh
bin/fpas refactor rename app.fpasproj --file main.fpas --line 12 --column 17 --new-name Calculate > rename.json
bin/fpas refactor apply --plan rename.json --dry-run
bin/fpas refactor apply --plan rename.json
```

`refactor apply --plan` accepts unified plans from `fpas refactor`,
`fpas edit --dry-run --json`, and `fpas check --fix --dry-run --json`.
Add `--dry-run` to validate hashes and preview the plan without writing files.
Rename and transform plans record absolute paths. From another working directory, pass the
plan's absolute path to `--plan`. `apply` checks the recorded inputs and regenerates the rename
and its byte edits. It stages every recovery copy before changing a source
file. Each file replacement is atomic and preserves the file's permissions.

The JSON report lists each staged file under `files`. If a replacement fails,
the command attempts to restore replaced files whose contents still match
the proposed edit. Inspect `recoveryPath` for the original bytes if a file's
status is `unresolved`. A `stagingDirectory` entry identifies staging data
that remains on disk.

| `status` | Exit | Meaning |
| --- | --- | --- |
| `applied` | 0 | The checked edits are on disk. |
| `already_applied` | 0 | The recorded after-state matches the files on disk. |
| `no_change` | 0 | The checked plan has an empty edit list. |
| `stale_plan` | 1 | A checked input changed. Create a fresh preview. |
| `invalid_plan` | 1 | The artifact is malformed or its edits differ from the regenerated plan. |
| `apply_failed` | 1 | Staging or replacement failed. Inspect `files` for recovery status. |

See the [rename plan](../../../../src/fpas/compiler/compiler/cli/refactor/plan.fpas) and
[apply tests](../../../../tests/fpas/compiler/conformance/query/refactorapply.fpas).
