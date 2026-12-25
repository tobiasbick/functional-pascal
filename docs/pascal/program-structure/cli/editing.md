# Create and edit files

Use `fpas new` to create a unit or test. Use `fpas edit` to change existing UTF-8 files.
You can edit incomplete sources, Markdown pages, and project manifests without loading a workspace.

Run edits and file creation from a directory containing the targets. Direct edits and
saved plans accept absolute paths inside it. Targets cannot traverse parent directories,
links or Git metadata. Patch headers must use relative paths.

Use the `hash` from [read](browsing.md) with `edit FILE --expected-hash HASH`
to reject stale line and literal replacements. A saved plan already carries its own hashes.
Use `--dry-run --max-bytes N` to bound the preview. An oversized JSON plan fails
without returning an incomplete plan.

## Create a unit or test

```sh
fpas new unit App.Clock --project-file app.fpasproj --dry-run
fpas new unit App.Clock --project-file app.fpasproj
fpas new test Tests.Clock --project-file tests.fpasproj
```

Supply a qualified unit name. The command checks the [project namespaces](../projects/projects.md#namespaces) and uses the source root from the manifest.
For example, `App.Clock` maps to `app/clock.fpas` below that root. The command creates missing parent directories.
It refuses to overwrite an existing file. A preview creates no directories or files.

For `new test`, use a tests project that discovers annotated tests.
Replace the generated example assertion with a check for the behavior you want to test.
The command leaves manifests unchanged. Add exports or project references separately when needed.

Without a manifest, use `--root DIR` to select a source root. The default is the current directory.
For a `Std.*` name the root represents `Std`. Use [init project](cli.md#creating-a-starter-project) for a new program.

## Replace text or lines

```sh
fpas edit main.fpas --replace "return 3;" --with "return 4;" --dry-run
fpas edit notes.md --lines 2:4 --with "Updated instructions"
fpas edit app.fpasproj --replace oldname --with newname
fpas edit main.fpas --lines 20:24 --stdin < body.txt
```

Choose one selector and one source of replacement text.

- `--replace` requires exactly one case-sensitive literal match. Overlapping matches count separately.
  The command inserts the replacement bytes exactly, including any final newline on standard input.
- `--lines` counts from one and includes both endpoints. The command replaces whole lines.
  It uses the first line ending in the file, or LF if the file has none.
  A nonempty replacement keeps the last selected line's terminator if the replacement has none.
- `--with` takes one argument. Use an empty argument to delete the selection.
  `--stdin` reads UTF-8 through EOF. The examples with input redirection use a shell that supports `<`.

## Apply a unified diff

```sh
fpas edit --patch --stdin --dry-run < change.diff
fpas edit --patch --stdin < change.diff
```

Use existing files relative to the current directory. Each file needs one pair of `---` and `+++` headers.
The paths must agree after removal of paired Git prefixes `a/` and `b/`.
List the hunks in source order. The command checks coordinates, line counts, context, and removed text.
If the counts differ, the message includes the file path, the hunk header, and the expected and actual counts.
Context lines count toward both totals. A missing newline marker adds no line.
It rejects overlapping changes, repeated files, paths through symbolic links, and parent directory traversal.
Use the unified diff marker `\ No newline at end of file` for an unterminated line.
File creation, deletion, and renaming are outside this patch format.

## Save and apply a preview

```sh
fpas edit notes.md --replace Draft --with Ready --dry-run --json > plan.json
fpas edit --plan plan.json --dry-run
fpas edit --plan plan.json
```

Save the JSON output as UTF-8 in a separate file. Each entry in `files` includes the absolute path,
`beforeHash`, `afterHash`, byte edits, and a unified diff. Byte offsets start at zero and exclude the end position.
`fpas edit --plan` accepts plans from `fpas edit --dry-run --json`, `fpas check --fix --dry-run --json`,
`fpas refactor rename`, and refactoring transformations.
Keep the plan private. It contains source text and paths. Apply only plans you trust.

The command regenerates the preview from the current input bytes and the saved edits.
If any input changed, create a new preview. The command checks all targets before writing.
It stages recovery copies, checks the bytes again, and restores earlier targets if a later replacement fails.
If recovery fails, the error identifies the retained staging directory.
These checks do not lock files against other writers.

Exit status 0 indicates success. Status 1 reports a rejected change or file error.
Status 2 reports incorrect command usage. Use `--json` for structured output.
Run [formatting](formatting.md) and [checks](cli.md#checking-sources-and-projects) separately.
Use [checked refactoring](refactoring.md) when a rename must follow symbol references.

## Source

- [Command definitions](../../../../src/fpas/compiler/compiler/cli/commands/editing/spec.fpas)
- [File creation](../../../../src/fpas/compiler/compiler/cli/commands/editing/create.fpas)
- [Dispatch and writing](../../../../src/fpas/compiler/compiler/cli/commands/editing/command.fpas)
- [Source snapshots and replacements](../../../../src/fpas/compiler/compiler/cli/commands/editing/content.fpas)
- [Unified diff input](../../../../src/fpas/compiler/compiler/cli/commands/editing/patch.fpas)
- [Saved previews](../../../../src/fpas/compiler/compiler/cli/commands/editing/plans.fpas)
