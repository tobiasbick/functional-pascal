# Lint a project or workspace

Run `fpas lint` to check source structure and dependencies in a `.fpasproj`
or `.workspace` file. Lint uses the [semantic model](compiler-source.md#semantic-model) for resolved dependencies.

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
cache](projects.md#cache-directory) as `fpas check` and runs the lint rules
with the current thresholds. If compiler analysis fails, the report includes
its diagnostics.

Use `--syntax-only` to run `long-file`, `wide-directory`, `deep-nesting`,
`unused-import`, `unused-library`, and `namespace-cycle` on the source syntax trees.
This mode reads project manifests and parses the source. Syntax errors appear in the diagnostics.

## Rules

| Rule | Severity | Finding |
| --- | --- | --- |
| `long-file` | Error | A production source file exceeds the physical line limit. Blank and comment lines count. |
| `wide-directory` | Error | A directory exceeds the entry limit. FPAS counts checked sources and their immediate source subdirectories. |
| `deep-nesting` | Warning | A statement or expression exceeds the control-flow depth limit. |
| `unused-import` | Error | No source reference uses the alias as a qualifier. Comments and strings do not count. |
| `unused-library` | Error | No `external` binding in the same file references the `library` declaration. |
| `namespace-cycle` | Error | Sibling namespaces depend on each other through used unit aliases. |
| `tangle` | Error | Checked declaration references form a cycle across units or exceed the local group limit. |
| `shallow-module` | Error | A unit exposes a wide routine interface. |
| `shallow-module` | Warning | A production source uses too many distinct exports from one unit. |

`if`, `case`, `for`, `while` and `repeat` each add one level of control flow.
Branches share their construct's level. Routines and closures start a new depth.
A plain block adds no depth. A warning points to the first construct over the
limit on each path.

Tangle analysis groups methods under their record and nested routines under
their enclosing declaration. For interface width, each public free routine
forms one group. Each public record groups its public methods. FPAS reports
the unit if the number of public routines is at least the number of private
routines and the applicable width exceeds the limit. A consumer dependency
counts each export once and applies when at least one export is a routine or
another nonconstant declaration. A source can use any number of constants
from a unit on their own. Test sources are exempt from file-length and
consumer-width checks.

| Option | Default | Applies to |
| --- | ---: | --- |
| `--held-in-mind N` | 7 | Local declaration cycles, unit interface groups and exports used by one source |
| `--max-directory-entries N` | 15 | Checked source entries in each directory |
| `--max-lines N` | 2000 | Physical lines in a production file |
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

Source [lint command and reports](../../../src/fpas/compiler/compiler/cli/commands/lint.fpas).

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

Source [baseline](../../../src/fpas/compiler/compiler/cli/commands/lintbaseline.fpas).

## Rule engine

- [Model](../../../src/fpas/compiler/compiler/analysis/lint/model.fpas) Defines the input and findings.
- [Sources](../../../src/fpas/compiler/compiler/analysis/lint/sources.fpas) Derives source ownership, headers, aliases, and nesting from syntax.
- [Layout](../../../src/fpas/compiler/compiler/analysis/lint/layout.fpas) Checks line counts, directories, control flow, unused aliases, and unused libraries.
- [Graph](../../../src/fpas/compiler/compiler/analysis/lint/graph.fpas) Finds strongly connected components.
- [Catalog](../../../src/fpas/compiler/compiler/analysis/lint/catalog.fpas) Collects declarations and interface facts by source file.
- [Architecture](../../../src/fpas/compiler/compiler/analysis/lint/architecture.fpas) Checks dependency cycles, unit interfaces and export usage.
