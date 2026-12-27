# Read SDK guides and look up the standard library

## SDK guides

```sh
fpas doc --topics
fpas doc language
fpas doc fpasm
fpas doc Std.Bytes.Scan.UntilEither
fpas doc projects --section Namespaces
fpas doc projects --json
fpas doc terminal-testing
fpas doc --doc-root ./bin/docs language
```

Use `fpas doc --topics` to list the offline guides. Add `--json` to get a `topics` array of names and summaries.
The installed compiler can list its topics and read guides without loading standard-library sources.
Names are case-sensitive. The text output is Markdown.

| Name | Read this guide to |
| --- | --- |
| `language` | Read the complete [agent reference](../../agents/README.md) in one call. |
| `fpasm` | [Write a checked kernel](../../agents/fpasm.md) and call it from FPAS. |
| `projects` | Define [projects and workspaces](../projects/projects.md). The full JSON response also includes `schemas.project` and `schemas.workspace`. |
| `testing` | [Create, run, and debug tests](testing.md). |
| `gui` | [Create a desktop window](../../std/ui/gui/first-app.md). |
| `gui-testing` | [Check a desktop control](../../std/ui/gui/testing.md) without a visible window. |
| `tui` | [Create a terminal application](../../std/ui/tui/first-app.md) and check it in process. |
| `terminal-testing` | [Test a running program](terminal-testing.md) through a pseudoterminal. |
| `mvu` | [Connect a model, view, update function, and background work](../../std/ui/mvu.md). |
| `patterns` | [Validate, transform, and persist data](../../agents/patterns.md). |
| `common-errors` | [Diagnose common errors](../../agents/common-errors.md). |

Use `--section TITLE` to read a heading and its subheadings. Quote a title with spaces.
Omit Markdown backticks. The match ignores ASCII case. An unknown heading lists available titles.

FPAS reads `NAME.md` from `docs/` beside the compiler.
Use `--doc-root DIR` to select another directory. Relative paths resolve from
the working directory. The last example runs from a checkout with a published SDK.
It reads `bin/docs/language.md`. The repository's `docs/` contains the source pages for the guides.
A missing, empty, or unreadable guide gives status
`unavailable` and exit code 1. An empty directory argument gives exit code 2.

The [command options](../../../../src/fpas/compiler/compiler/cli/docs/requests.fpas) select a
[guide](../../../../src/fpas/compiler/compiler/cli/docs/guides.fpas) or a
[section](../../../../src/fpas/compiler/compiler/cli/docs/sections.fpas) from the files produced during
[SDK publication](../build/build-source.md#sdk-guides). See the [guide and member tests](../../../../tests/fpas/compiler/conformance/query/docguides.fpas).
The [relocated SDK fixture](../../../../tests/native/toolchain/sdkfixture.fpas) copies only the compiler and its runtime dependencies, standard units, and guides.
The [offline guide tests](../../../../tests/native/toolchain/offlineguides.fpas) resolve guide links and run examples from this copy.
They also run the `fpas doc` lookups from the [FPAS skill](../../../../.agents/skills/fpas/SKILL.md) and the [FPASM skill](../../../../.agents/skills/fpasm/SKILL.md).
The [installed SDK tests](../../../../tests/native/toolchain/installedsdk.fpas) verify terminal paths and runtime deployment.

## Standard-library lookup

```sh
bin/fpas doc Std
bin/fpas doc Std.Console
bin/fpas doc ReadText
bin/fpas doc Std.Io.Fs.File.ReadText
bin/fpas doc Std.Ui.Gui.Views.View.Button
bin/fpas doc Std.Test.Gui.Session.Paint
bin/fpas doc Std.Ui.Tui.Views.Flow.Gap
bin/fpas doc --json Std.Io.Fs.File
```

Pass `Std`, a namespace, a unit, a short declaration name, or a unit and
declaration name. Names are case-sensitive. The command reads top-level public
functions, procedures, types and constants from the installed SDK's FPAS
sources. It marks `Std.Process`, `Std.Execution.Atomics`, `Runtime.Layout` and
`Runtime.Memory` as `built in`. The compiler supplies these declarations.
Use `fpas doc Std.Execution.Atomics.U64` to look up a shared cell type.

- `fpas doc Std` lists public units under `Std`. Namespace lookups use unit
  headings. A lookup for a specific unit also parses its declarations.
- A unit, such as `fpas doc Std.Console` or the short `fpas doc Console`,
  prints its `uses` clause, its routines, types and constants with the first
  documentation line of each, and its child units.
- A declaration prints its documented spelling, an aliased `uses` clause, the
  source signature and its location, followed by any consecutive `//` lines
  above the declaration. A type or constant shows its complete definition.
- A named type alias includes its target when the target is public.
  Run `fpas doc Std.Console.IoError` to see the variants defined by `Std.Io.Fs.IoError`.
- Append a field, method, or variant name to a public type. For example, `fpas doc Std.Text.Json.JsonDocument.GetNode`
  uses the public import even when the definition is in an internal unit.

If a short name matches several declarations or units, `doc` prints the fully
qualified commands in alphabetical order on stderr. For example, `fpas doc ReadBytes`
offers `fpas doc Std.Io.Fs.File.ReadBytes` and `fpas doc Std.Io.Fs.ReadBytes`.
If nothing matches, `doc` lists close names under `Did you mean:`. For example,
`fpas doc WriteLine` offers `fpas doc Std.Console.WriteLn`. A missing name in a
known unit also lists the unit's public declarations. When the type name is missing,
`fpas doc Std.Ui.Gui.Views.Button` suggests `fpas doc Std.Ui.Gui.Views.View.Button`.
For other controls, use `fpas doc --search Button --scope Std.Ui.Gui`.

The `ReadText` result includes a complete example that handles both
`Ok` and `Error`. Save the Pascal code block as `read-text.fpas`,
then build it with `fpas build read-text.fpas ./read-text`.
Create `input.txt` and start `./read-text`. The conformance suite builds and runs the example from `doc`.

With `--json`, `doc` writes one lookup result to stdout after it parses
the command arguments.

| Field | Meaning |
| --- | --- |
| `version` | Report format version (`1`) |
| `status` | `ok`, `ambiguous`, `not_found`, `internal`, `unavailable` or `invalid` |
| `query` | The name as passed |
| `message` | Reason for failure or ambiguity. If an SDK file fails to load or parse, read the diagnostic text here. |
| `unit` | The selected unit's `name`, `import` and `builtin` flag, or `null` |
| `declarations` | Matches, public alias targets, or the selected unit's declarations, each with `name`, `kind`, `import`, `signature`, `documentation` and `source` (`file`, `line`, `column`, or `null` for built-in routines) |
| `units` | Listed or matching units, each with `name` and `builtin` |
| `suggestions` | Qualified names that resemble a missing name, closest first |
| `hint` | Next step for a failed lookup |
| `document` | Present on successful guide lookups. Contains `format` (`markdown`) and `content` (the complete text) |

For a routine with [CPU variants](../compiler/fpasm.md#cpu-variants), `doc` shows one declaration and a `CPU variants` line.
The JSON declaration includes `variants` in order of increasing requirements.
For example, `fpas doc Std.Bytes.Scan.UntilEither --json` reports `["baseline","avx2"]`.
The list describes the unit on every host. It does not report the active CPU.

The lookup reads the SDK from any working directory.
The exit status is `0` for `ok`, `2` for `invalid`, and `1` for other lookup results.
Invalid command options exit with status `2` and use the shared
[diagnostic format](diagnostics.md) with code `FP0001`.

See the [public standard units](../../std/README.md), [command dispatch](../../../../src/fpas/compiler/compiler/cli/docs/command.fpas),
[name resolution](../../../../src/fpas/compiler/compiler/cli/docs/lookup.fpas), [declaration reader](../../../../src/fpas/compiler/compiler/cli/docs/catalog.fpas),
and [output formats](../../../../src/fpas/compiler/compiler/cli/docs/output.fpas).

## Search the SDK

```sh
fpas doc --search read
fpas doc --search "working directory" --scope guides
fpas doc --search Button --scope Std.Ui.Gui
fpas doc --search Start --scope Std.Ui.Mvu.Command
fpas doc --search 'result of (string' --json --limit 10
fpas doc --search ReadTxt
fpas doc --search read --json --limit 10 --cursor '<nextCursor>'
```

By default, search covers guide headings and text, public declarations, type members, and compiler built-ins.
Use `--scope guides` for guides alone, `--scope Std` for APIs alone, or a case-sensitive qualified name for that name and its descendants.
For example, `Std.Ui.Gui` excludes `Std.Ui.Tui`. A guide match includes the command to read that section.
Use `--doc-root DIR` for another set of guides. A guide directory can contain a subset of the topics.

It compares short and qualified names, signatures, and documentation comments
without ASCII case. Exact names come first, followed by prefixes, substrings,
close spellings, signature matches, and comment matches. Equal ranks sort by
qualified name.

Text output shows a summary for each result. Pass its qualified name to `fpas doc`
for the full declaration, source location, and examples. A search with no matches
succeeds with an empty list. Use `--std-root DIR` to search another SDK.

In JSON, `declarations` and `sections` share one page. Each section gives its `topic`, `heading` and a short `excerpt`.
For a heading match, the excerpt is empty. `totalCount` counts both kinds of result. `--limit` accepts
1 through 1000 and defaults to 100. To continue, use `--json` and pass the
`nextCursor` value with the same search term, scope, and roots. Changes to the result
snapshot return `stale_cursor`. See the [shared paging fields](source-queries.md#paging-result-lists).

Use [`fpas doc FP5206`](diagnostics.md#explain-a-diagnostic) to explain a diagnostic code.

See the [search implementation](../../../../src/fpas/compiler/compiler/cli/docs/search.fpas)
and [search and diagnostic help tests](../../../../tests/fpas/compiler/conformance/query/docsearch.fpas).
