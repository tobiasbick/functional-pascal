# Change declarations and check callers

Use `fpas refactor` to preview a change in a program, project, or workspace.
Choose a context that includes the declaration and its callers. The compiler checks only that context.
The original sources must pass the check. For incomplete programs, use [text edits](editing.md).

## Change a signature

Suppose `Math.Read()` needs an integer argument. Supply the complete heading with visibility and the final semicolon.
The following command adds `7` to each direct call that resolves to this declaration.

```sh
fpas refactor change-signature suite.workspace --symbol Math.Read --with "public function Read(N: int64): int64;" --append-argument 7 --fmt > plan.json
fpas refactor apply --plan plan.json
```

Check the exit status and read `preview.files` in the JSON before you apply the plan.
Each file has a diff and the hashes for the change. The preview leaves the source files unchanged.
The routine body stays in place. If callers need different expressions, prepare their edits against the original text.

```sh
fpas edit main.fpas --replace "M.Read() + M.Read()" --with "M.Read(1) + M.Read(2)" --dry-run --json > callers.json
fpas refactor change-signature suite.workspace --symbol Math.Read --with "public function Read(N: int64): int64;" --plan callers.json > plan.json
```

## Select a declaration

Use a case-sensitive name with `--symbol`. Add `--file` to restrict the search.
Alternatively, supply a file, line, and UTF-8 byte column. Both numbers start at one.
Use [source queries](source-queries.md) to find the position.

```sh
fpas refactor replace suite.workspace --file math.fpas --line 4 --column 17 --stdin < read.txt
fpas refactor replace suite.workspace --symbol Math.Read --replace-doc --stdin < documented-read.txt
fpas refactor move suite.workspace --symbol Math.Read --to arithmetic.fpas --plan move-imports.json
```

- `replace` takes a complete routine, type, constant, or global variable.
  It keeps the adjacent `//` documentation. Use `--replace-doc` to include those lines in the replacement.
- `move` transfers a top-level declaration and its documentation to another editable file.
  Supply any required import and caller changes with `--plan`.
- For `replace`, `add-routine`, and `change-signature`, choose `--with TEXT` or `--stdin`.
  Input redirection in these examples requires a shell that supports `<`.

## Edit a file

```sh
fpas refactor add-use main.fpas --unit Std.Console --alias Console
fpas refactor remove-use main.fpas --alias Console
fpas refactor add-routine main.fpas --stdin < helper.txt
fpas refactor extract main.fpas --lines 12:14 --name ShowTotal
```

When `CONTEXT` is a `.fpas` file, `--file` defaults to `CONTEXT`.
Pass `--file PATH` when `CONTEXT` is a project or workspace.
Each example produces a separate preview. Pass `--apply` to apply a valid preview immediately.
Remove an import by its local alias.
Supply one complete function or procedure for `add-routine`.
For `extract`, select whole statements in the main block of a routine.
The range includes both lines. The command creates a nested procedure without parameters and inserts a call.
The selected statements cannot contain `return`, `break`, `continue`, or `using`.

## Check a set of edits

```sh
fpas edit --patch --stdin --dry-run --json < changes.diff > edits.json
fpas refactor validate suite.workspace --plan edits.json --fmt > plan.json
fpas refactor apply --plan plan.json
```

Use `validate` to check a [saved edit preview](editing.md#save-and-apply-a-preview) on its own.
Pass `--apply` to `validate` or any transformation command to write valid edits immediately.
You can also attach it to any transformation above. All edits must use the original file positions and must not overlap.
With `--fmt`, the formatter processes each changed file in memory before the compiler checks the result.
If the proposed source fails the check, `validation_failed` contains diagnostics for that source.

Apply the saved JSON unchanged. The command checks the source hashes, rebuilds the preview, and verifies the input snapshot.
If an input changed, create a new preview. If a write fails, the command tries to restore each file it changed.
Inspect the file statuses in the failure report. If recovery fails, use the reported `recoveryPath` to recover the original.

## Source

- [Command definitions](../../../../src/fpas/compiler/compiler/cli/commands/transform/spec.fpas)
- [Command execution](../../../../src/fpas/compiler/compiler/cli/commands/transform/command.fpas)
- [File edits](../../../../src/fpas/compiler/compiler/cli/commands/transform/changes.fpas)
- [Declarations and imports](../../../../src/fpas/compiler/compiler/cli/commands/transform/declarations.fpas)
- [Call sites and extraction](../../../../src/fpas/compiler/compiler/cli/commands/transform/routines.fpas)
- [Validation and publication](../../../../src/fpas/compiler/compiler/cli/commands/transform/transaction.fpas)
