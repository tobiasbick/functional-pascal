# Select tests by changed source

Use `fpas query dependencies` to inspect imports. Use `fpas test --affected` to select tests that depend on changed sources.
Both commands use the imports that the compiler resolves for the current target.

## Inspect imports

```sh
fpas query dependencies suite.workspace --file shared.fpas
fpas query dependencies suite.workspace --file shared.fpas --json --limit 20
```

Supply a program, project, or workspace that includes the file and its consumers.
Resolve `--file` from the current directory. Each row describes a relationship to that file.

| Relation | Meaning |
| --- | --- |
| `import` | The selected source imports this unit directly. |
| `builtin` | The compiler supplies the import. The file field is empty. |
| `consumer` | This source imports the selected unit directly or through other units. |

Read each chain from the consumer to its dependency.
For example, `Indirect -> Bridge -> Shared` means that `Indirect` imports `Bridge`, which imports `Shared`.
The command shows one shortest chain per consumer.
JSON rows in `items` contain `relation`, `unit`, `file`, and `chain`.
Use `--cursor` with the returned `nextCursor` and the same selectors to continue.

## List and run tests

```sh
fpas test suite.workspace --affected --changed shared.fpas --list
fpas test suite.workspace --affected --changed shared.fpas --changed other.fpas --list --json --limit 20
fpas test suite.workspace --affected --changed shared.fpas --json
```

Repeat `--changed` for each changed path. The selection includes tests in these files and in their direct and indirect consumers.
All cases from an affected test file qualify. Each test appears once.
For a standard library edit, pass the changed file under the active standard library root.
Use `--std-root src/fpas/std` to select the checkout sources.
The graph includes implicit imports such as `Std.Text.Format` for string interpolation.
Text reports show the reason in brackets. JSON catalog rows and test results include `selectionReason`.
The runner still builds and discovers tests for the selected projects.
The selection limits which cases run. A valid selection can have zero cases.

## Use a saved plan

```sh
fpas edit shared.fpas --replace "Value: int64 := 7" --with "Value: int64 := 8" --dry-run --json > edits.json
fpas test suite.workspace --affected --plan edits.json --list
fpas refactor validate suite.workspace --plan edits.json > checked.json
fpas refactor apply --plan checked.json
fpas test suite.workspace --affected --plan checked.json
```

Supply an [edit preview](editing.md#save-and-apply-a-preview) or a [checked edit plan](transformations.md#check-a-set-of-edits).
The runner checks the saved file list and compares current file hashes with the original and proposed hashes.
For an unchanged input, it reconstructs the proposal and checks the saved diff.
For an applied change, it verifies the resulting hash.

The runner always tests the files on disk. Before you apply a plan, use `--list` to inspect the selection.
Apply the plan before you test the proposed code.

## When to run all tests

The runner includes all tests in the selected scope when it cannot verify the dependency data.
Examples include a changed manifest, an unknown path, a stale plan and an incomplete import graph.
With `--no-build`, the runner uses the complete verified test build.
A missing test source in the graph selects every case in that project.
The reason starts with `full suite`. Project, name, and failure filters still apply.
Compilation errors can still prevent a run.

The graph covers source imports. Select tests that read external files or start other programs separately.
In an FPAS checkout, the [SDK selector](../build/sdk-driver.md#test-selection) also checks literal fixture references.

## Source

- [Resolved imports and reverse chains](../../../../src/fpas/compiler/compiler/cli/shared/dependencies.fpas)
- [Query output](../../../../src/fpas/compiler/compiler/cli/commands/browse/dependencies.fpas)
- [Plan verification](../../../../src/fpas/compiler/compiler/cli/shared/planformat.fpas)
- [Test selection](../../../../src/fpas/compiler/compiler/cli/test/affected.fpas)
- [Conformance tests](../../../../tests/fpas/compiler/conformance/cli/affected.fpas)
