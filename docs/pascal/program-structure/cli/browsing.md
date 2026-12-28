# Find and read files

Use these commands before a build or while the source has errors.
Plain text search reads files directly. It does not check the workspace or resolve imports.

Use `--max-bytes N` to limit a result page in UTF-8 bytes. If it does not fit,
the command returns an error instead of splitting a row or a JSON document.
Reduce `--limit` or increase the byte budget. Error diagnostics are outside the budget.
`read --json` includes the whole file's `hash` for [direct edits](editing.md).
The separate `snapshotId` belongs to the paging cursor.

## Select files

```sh
fpas files --tree
fpas files src --glob "**/*.fpas"
fpas files --project-file app.fpasproj
fpas files --tests --glob "*.fpas"
```

`files` lists regular files in path order. The default root is the current directory.
Use `--tree` to group the names under directory headings in text output.
Pass a file to select only that file. A directory walk skips symbolic links.

`files` and `search` accept the same filters.

- `--glob` matches a file name. If the pattern contains a slash, it matches a path relative to the selected root.
  Use `*` and `?` within a component. Use `**` as a complete component to match zero or more directories.
- `--project-file` selects FPAS sources from a project or workspace manifest in place of a search root.
  It returns absolute paths. Write path patterns relative to the manifest directory.
- `--tests` selects files under `test` or `tests` and names that end in `test.fpas` or `tests.fpas`, ignoring ASCII case.

Directory walks skip `.git`, `.bootstrap`, `.build`, `.fpas-cache`, `.temp-data`, and `node_modules`.
They also skip `build` and `bin` at the selected root.
Each directory can add rules in `.gitignore`. The reader supports name and path globs, leading and trailing slashes, and `!` exceptions.
It reads rules from the selected root down. It skips excluded directories before descending into them.
It does not load global Git settings. Pass an excluded file explicitly to inspect it.

## Find matching lines

```sh
fpas search "Duplicate name" --path src --context 3
fpas search "Duplicate name" --tests
fpas search "FP[0-9]+" --regex --glob "*.md"
fpas search "Start" --kind parameter
```

Use `--path` for one file or directory. Search is case-sensitive and literal by default.
Use [regular expressions](../../std/text/regex.md) with `--regex`.
The command skips files with NUL bytes or invalid UTF-8.
It reports the first match on each matching line. Columns count UTF-8 bytes from one.
Use `--context N` for up to 100 lines on each side.

Use `--kind comment` or `--kind string` to search FPAS tokens, including their delimiters.
Use `--kind parameter` to search parameter names in declarations.
These filters use active FPAS source for the current target. A regular expression applies to each selected region on a line.

## Read a file or declaration

```sh
fpas read main.fpas
fpas read main.fpas --lines 40:90
fpas read main.fpas --around 125 --context 15
fpas query outline main.fpas
fpas read main.fpas --symbol Main.Outer.Inner
```

Line numbers start at one. Both ends of a range are inclusive.
Use decimal digits without leading zeros. If the last line number exceeds
the file length, `read` stops at the end of the file.
`--around` includes five lines on each side by default.
Choose one of `--lines`, `--around`, and `--symbol`.

The outline shows line ranges, declaration signatures and nested routines.
Use a short name or a unique qualified suffix with `--symbol`.
The parser can return declarations and syntax diagnostics together.
Use [checked source queries](source-queries.md) for cross-file references and resolved types.

## Read another page

Each command returns up to 100 items by default. Set `--limit` to a value from 1 to 1000.
In text mode the command writes a continuation hint to standard error.
In JSON mode read `items`, `diagnostics`, `totalCount`, `truncated`, `snapshotId`, and `nextCursor`.
Repeat the command with the same selectors and `--cursor TOKEN` until `nextCursor` is null.
Restart without the cursor if the selected paths or matching contents change.

Exit status 0 includes empty search results. Status 1 reports a file or syntax error.
Status 2 reports invalid options or a cursor that cannot resume the request.

## Source

- [Command definitions](../../../../src/fpas/compiler/compiler/cli/commands/browse/spec.fpas)
- [Dispatch and numbered lines](../../../../src/fpas/compiler/compiler/cli/commands/browse/command.fpas)
- [File selection](../../../../src/fpas/compiler/compiler/cli/commands/browse/inventory.fpas)
- [Search](../../../../src/fpas/compiler/compiler/cli/commands/browse/search.fpas)
- [Declaration tree](../../../../src/fpas/compiler/compiler/cli/commands/browse/structure.fpas)
- [Reports](../../../../src/fpas/compiler/compiler/cli/commands/browse/report.fpas)
