# Lint a project or workspace

Run `fpas lint` to check source structure and dependencies in a `.fpasproj`
or `.workspace` file. Lint uses the [semantic model](../build/compiler-source.md#semantic-model) for resolved dependencies.
Source checks skip a leading [UTF-8 byte order mark](../../std/text/utf8.md).
They recognize CR, LF and CRLF even in inactive branches.

Use `--write-baseline FILE --dry-run` to validate a baseline without saving it.
Choose a local path outside Git metadata without links or parent traversal.

```sh
bin/fpas lint app.fpasproj
bin/fpas lint fpas.workspace --json
bin/fpas lint --syntax-only fpas.workspace --json
bin/fpas lint fpas.workspace --max-lines 500 --max-nesting 3
```

The command checks sources owned by the selected projects or their references.
Semantic lint reuses checked units from the same [configured
cache](../projects/projects.md#cache-directory) as `fpas check` and runs the lint rules
with the current thresholds. If compiler analysis fails, the report includes
its diagnostics.

Use `--syntax-only` to run `long-file`, `wide-directory`, `deep-nesting`,
`unused-import`, `unused-library`, `missing-doc-link`, `missing-doc-comment`,
`trivial-contract`, `unreachable-code`, and `namespace-cycle` on the source syntax trees.
This mode reads project manifests and parses the source. Syntax errors appear in the diagnostics.

## Rules

| Rule | Severity | Finding |
| --- | --- | --- |
| `long-file` | Error | A production source file exceeds the code-line limit. Blank and full-line `//` comments do not count. |
| `wide-directory` | Warning | A directory exceeds the entry limit. FPAS counts checked sources and their immediate source subdirectories. |
| `deep-nesting` | Warning | An `if`, `for`, `while`, or `repeat` statement exceeds the control-flow depth limit. `case` does not add depth. |
| `unused-import` | Error | No source reference in any target branch uses the alias as a qualifier. Comments and strings do not count. |
| `unused-library` | Error | No `external` binding in any target branch of the same file references the `library` declaration. |
| `missing-doc-link` | Warning | The file's first comment does not contain a `[Documentation](../)` link. |
| `missing-doc-comment` | Warning | A `public` top-level declaration in a unit has no preceding `//` comment line. |
| `trivial-contract` | Error | A routine declares `requires true;` or `ensures true;`. |
| `unreachable-code` | Warning | A statement follows an unconditional `return`, `panic`, `break`, or `continue` in the same block. |
| `namespace-cycle` | Error | Sibling production namespaces depend on each other through used unit aliases. |
| `tangle` | Error | Checked declaration references form a cycle across units. |
| `tangle` | Warning | A declaration cycle stays within one file and exceeds the local group limit. |
| `shallow-module` | Warning | A unit exposes too many public routine groups, or a production source uses too many distinct routine exports from one unit. |
| `unused-private` | Warning | A private, unannotated top-level declaration has no references in the workspace. |

`if`, `for`, `while`, and `repeat` each add one level of control flow.
`case` does not add depth. Branches share their construct's level. Routines
and closures start a new depth. A plain block adds no depth. A warning points
to the first construct over the limit on each path.

Tangle analysis groups methods under their record and nested routines under
their enclosing declaration. For interface width, each public free routine
forms one group. Each public record groups its public methods. A consumer
dependency counts each distinct routine or method export once. Constants,
variables, types, fields, and enum variants do not count toward consumer width.
Test sources are exempt from file-length, namespace-cycle, and consumer-width checks.

| Option | Default | Applies to |
| --- | ---: | --- |
| `--held-in-mind N` | 7 | Local declaration cycles, unit interface groups and exports used by one source |
| `--max-directory-entries N` | 15 | Checked source entries in each directory |
| `--max-lines N` | 2000 | Code lines in a production file |
| `--max-nesting N` | 4 | Control-flow depth |
| `--limit N` | 100 | Findings to display, from 1 to 1000 |
| `--syntax-only` | Off | Source layout and syntax rules |

## Reports

Text reports go to stderr. Each finding shows its absolute path, rule,
severity and a marked source excerpt. The report shows up to two related
locations and counts any others. Notes in the same file use line and column.
Notes in another file include its absolute path.

`--json` writes one object to stdout with all related locations.
Each finding includes `rule`, `key`, `severity`, `project`, `location`, `message`
and `related`. Project paths and source locations are absolute. Cycle findings
also include `cycleEdges` as portable identifiers.

Ranges use one-based lines and UTF-8 byte columns. `totalCount` and
`errorCount` include all active findings, even if `truncated` is true.
`suppressedCount` counts errors covered by the baseline.

| Status | Exit code | Meaning |
| --- | ---: | --- |
| `ok` | 0 | No active errors. Warnings can remain. |
| `findings` | 1 | At least one active error. |
| `analysis_failed` | 1 | FPAS could not complete the compilation checks. |
| `failed` | 1 | FPAS could not write the baseline. |
| `usage_error` or `invalid_baseline` | 2 | The arguments or baseline are invalid. |

Source [lint command and reports](../../../../src/fpas/compiler/compiler/cli/commands/lint.fpas).

## Baseline

Record errors already present in a project or workspace. Apply the baseline
with the same context name and thresholds.

```sh
bin/fpas lint fpas.workspace --write-baseline lint-baseline.json
bin/fpas lint fpas.workspace --baseline lint-baseline.json --json
```

FPAS writes the baseline after successful source analysis. An existing file
must be a baseline for this context and these thresholds. Source files and
project manifests are protected. A baseline suppresses matching errors.
A cycle remains covered while all its edges appear in a saved cycle. A new
edge is reported again. Warnings remain visible.

Source [baseline](../../../../src/fpas/compiler/compiler/cli/commands/lintbaseline.fpas).

## Rule engine

- [Model](../../../../src/fpas/compiler/compiler/analysis/lint/model.fpas) Defines the input and findings.
- [Sources](../../../../src/fpas/compiler/compiler/analysis/lint/sources.fpas) Derives source ownership, headers, aliases, libraries, and nesting from syntax.
- [Inactive](../../../../src/fpas/compiler/compiler/analysis/lint/inactive.fpas) Scans inactive directive branches for alias and library references.
- [Layout](../../../../src/fpas/compiler/compiler/analysis/lint/layout.fpas) Checks code-line counts, directories, control flow, unused aliases, and unused libraries.
- [Hygiene](../../../../src/fpas/compiler/compiler/analysis/lint/hygiene.fpas) Checks doc links, doc comments, trivial contracts, and unreachable code.
- [Graph](../../../../src/fpas/compiler/compiler/analysis/lint/graph.fpas) Finds strongly connected components.
- [Catalog](../../../../src/fpas/compiler/compiler/analysis/lint/catalog.fpas) Collects declarations and interface facts by source file.
- [Architecture](../../../../src/fpas/compiler/compiler/analysis/lint/architecture.fpas) Checks dependency cycles, unit interfaces and routine export usage.
- [Semantic](../../../../src/fpas/compiler/compiler/analysis/lint/semantic.fpas) Checks unused private top-level declarations.
