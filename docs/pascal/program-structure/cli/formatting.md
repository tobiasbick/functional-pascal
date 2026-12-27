# Format FPAS sources

## Command line

```sh
bin/fpas fmt app.fpasproj
bin/fpas fmt fpas.workspace
bin/fpas fmt main.fpas helper.fpas
bin/fpas fmt src/*.fpas
bin/fpas fmt --recursive src
bin/fpas fmt --check --list src/fpas/compiler
bin/fpas fmt --check --json fpas.workspace
bin/fpas fmt --diff main.fpas
bin/fpas fmt --stdout main.fpas > formatted.fpas
bin/fpas fmt --check --recursive --exclude '**/invalid/**' .
bin/fpas fmt --stdin < generated.fpas
```

Supply one or more `.fpas` or `.fpasm` files, directories, `.fpasproj` files, `.workspace`
files, or source patterns. The formatter processes each source once in
normalized path order.
The [repository attributes](../../../../.gitattributes) select LF line endings for both source types.

- A directory selects its immediate `.fpas` and `.fpasm` files in write mode. Add
  `--recursive` to include descendants. Check and preview modes search
  directories recursively. Traversal skips symbolic links and subdirectories
  named `.git`, `.temp-data`, `.bootstrap`, `.build`, `bin`, `obj`, or `node_modules`.
- A [project](../projects/projects.md#project-files-fpasproj) selects its source files from
  `namespaces`, `entry`, and `entries`. Select a referenced project as an
  additional input to format its sources.
- A [workspace](../projects/projects.md#workspace-files-workspace) selects sources from
  the projects it lists.
- A source pattern can use `*` for any number of characters or `?` for one
  character within a path component. The shell can expand a pattern into
  paths. FPAS expands a pattern if it receives it as an argument.
- Repeat `--exclude GLOB` to skip selected sources before reading them.
  A pattern without a path separator matches the file name at any depth.
  Path patterns are absolute or relative to the working directory. Use
  `*` and `?` within a component, and `**` as a whole component to match
  zero or more directories. On Windows, matching ignores ASCII case. On
  Linux, matching is case-sensitive. Quote exclusions so the shell passes
  them to FPAS.
  If exclusions remove every discovered source, the command succeeds with
  no files to format.

By default, the formatter atomically replaces each changed, syntactically
valid file and preserves its permissions. It skips failed files, reports
their diagnostics on stderr, and continues. The command exits with status
`1` if any file fails. It exits with status `0` when all selected files succeed.

The formatter stages valid changes together and attempts rollback on publication failure.
With `--diff --max-bytes N`, it stops before a file diff would exceed the remaining
UTF-8 budget. Earlier complete diffs may already be on stdout.

Check, diff, and preview modes leave the files untouched. `--stdout` requires one
source and writes its formatted UTF-8 text to stdout. All modes format source
for every target selection described by the
[target directives](../../language/basics/target-directives.md). This includes
operating systems and architectures named only in the source. When multiple
selections share code, the order of target values in the source determines
which selection supplies the layout.

Use two spaces per structural level. Put bodies, branches, and members on
separate lines. Separate the file heading, uses aliases, and main block with
one blank line. Put one blank line before and after `end program;` and `end unit;`.
Keep authored blank lines between related sections and normalize repeated blank
lines to one. Wrap supported lists and
binary expressions toward 100 display columns. Put logical operators at the
start of continuation lines. Put the other binary operators at the end of
the preceding line.

The formatter checks that formatting preserves syntax, tokens, comments, and
target directives. It preserves any UTF-8 BOM and uses the first line-ending
style for new line breaks, or LF for a single-line file.

The formatter treats an [interpolated string](../../language/basics/interpolation.md) as one token.
It keeps the expressions inside the string unchanged. It can wrap the surrounding call or expression.

On the same line, leave one space after commas, semicolons and type colons
when another token follows. Leave one space around assignment and binary
operators. Separate word operators from adjacent operands. Put unary `-`
directly before its operand, with a space before an opening delimiter.
Keep member dots, range delimiters, and the inside
edges of parentheses and brackets tight. Place commas, semicolons and
colons directly after the preceding token. These tight edges also cover
empty dictionaries written as `[:]`. Keep spaces that prevent separate
tokens from joining as a decimal literal or range operator.

The formatter indents a local routine one level from the enclosing routine.
This indentation includes the comments on the declaration and the closing `end function;` or `end procedure;`.
The enclosing `begin` returns to the indentation of the enclosing declaration.

Put each `uses` clause on its own line. The formatter sorts clauses by full
unit name, with `Std` and `Std.*` first. It puts a blank line after the standard
library group when other imports follow. Attached comments move with their
clauses. Directives and detached comments mark group boundaries. A comment
between tokens can keep a clause on several lines.

`--check` exits with status `0` if all selected files are formatted and status
`3` if any file needs changes. `--dry-run` is an alias for `--check`. By default, `--check` writes formatting changes
as `path:line:column: FP3501: message` on stderr. In files with target
directives, layout diagnostics mark the first change in each source region.
In other files, layout diagnostics give the expected line breaks and indentation.

- `--diff` prints a unified diff on stdout and uses the same exit statuses
  as `--check`.
- `--check --list` prints one absolute path per changed file on stdout. If a
  source or input fails, the command writes the diagnostic to stderr.
- `--check --json` prints one JSON document on stdout. `files` contains
  each checked source's absolute `path`, `changed` flag, and `written: false`.
  If a source or input fails, `files` is empty and `diagnostics` describes the
  failure. Invalid arguments use the common [usage diagnostic](diagnostics.md).
  `success` is true when all selected files are formatted.
- `--json` without `--check` formats in place. The report lists each successful
  file and sets `written` for files it changed. Failed files appear in
  `diagnostics`.

Choose one of `--diff`, `--list`, `--json`, or `--stdout`.
`--list` requires `--check`.
`--stdout` exits with status `0` on success.
Invalid arguments or inputs that discover no sources exit with status `2`. Input failures
and syntax errors exit with status `1`. If formatting would change the
source's tokens, comments, or target regions, the formatter reports `FP3502`.
Use `fpas check` to check names and types.

## FPASM units

The formatter uses the [FPASM grammar](../compiler/fpasm.md) for a `.fpasm` path.
It indents block labels by two spaces and instructions by four spaces.
It keeps comments, target directives and the order of CPU variants. Put each instruction on its own line before formatting.

## Standard input

`--stdin` reads UTF-8 through EOF and prints formatted source on stdout. It
accepts a complete program or unit, a sequence of statements, or top-level
declarations. Fragments keep their own indentation level and need the
terminators required by FPAS syntax. It accepts empty input and writes no files.

Use `--stdin --check` to check without printing the source, or
`--stdin --diff` to print the changes. Both return status `3` when formatting
would change the input. `--stdin --check --json` reports one entry with the
virtual path `<stdin>`. Syntax and input errors also use that path and
return status `1`. Omit positional paths, `--recursive`, `--exclude`, and
`--list` when reading stdin.

See the [format command](../../../../src/fpas/compiler/compiler/cli/format/command.fpas),
[unified diff writer](../../../../src/fpas/compiler/compiler/cli/format/diff.fpas), [formatter](../../../../src/fpas/compiler/compiler/cli/format/check.fpas) and [formatting tests](../../../../tests/fpas/compiler/conformance/cli/formatting.fpas).
