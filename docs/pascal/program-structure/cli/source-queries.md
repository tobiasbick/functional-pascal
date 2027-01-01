# Checked source queries

Use `fpas query` to inspect source without changing it. The commands below write one JSON document to stdout.
For the syntax tree and imports, see [outline](browsing.md) and [dependencies](affected-tests.md).

## Analysis context

Choose a source file, project or workspace. FPAS uses the same unit resolution and [cache](../projects/projects.md#cache-directory) as `check`.
Each query reads one snapshot of the context and its loaded dependencies.
Use absolute paths or paths relative to the working directory.

With `--stdin`, FPAS reads the selected file from standard input. It does not cache the proposed source.
You can omit the context. For a project or workspace, specify `--file PATH` so FPAS can select its owner.

| Select | Arguments |
| --- | --- |
| A position for `complete` or `type` | `--file PATH` with `--line N --column N` or `--offset N`. You can omit the path for standalone stdin. |
| A declaration for `definition`, `inspect`, `refs`, `callers` or `callees` | Use a position or `--symbol NAME`. A symbol accepts a short or qualified name and an optional `--file` filter. |
| Names for `find` | `--name NAME` and an optional `--match` mode. Here `--file` gives the logical path for stdin. |

Name matching is case-sensitive. Lines and UTF-8 byte columns start at one. Byte offsets start at zero.
Ranges contain `file`, `line`, `column`, `endLine`, `endColumn`, `startByte` and `endByte`. Ends are exclusive.

Read `status` even on failure. The report uses `version: 1` and `positionEncoding: "utf-8"`.

| Status | Exit | Meaning or action |
| --- | ---: | --- |
| `ok` | 0 | The query succeeded. A list can be empty. |
| `not_found` | 1 | No supported result matches the position or symbol. |
| `ambiguous` | 1 | Review up to 20 candidate `matches`, `totalCount` and `truncated`. Qualify the name or add `--file`. |
| `not_callable_target` | 1 | Select a named routine for `callers` or `callees`. |
| `partial` | 1 | Check [which results are available](#using-partial-results). |
| `file_not_analyzed` | 1 | The context did not load the file. Check its path and imports. |
| `source_changed` | 1 | The file changed during analysis. Retry the query. |
| `stale_cursor` | 1 | The snapshot changed or is unavailable. Restart without `--cursor`. |
| `failed` | 1 | Read the [compiler diagnostics](diagnostics.md). |
| `invalid_position`, `usage_error` | 2 | Use `message` to correct the position or arguments. |
| `invalid_cursor` | 2 | Use a cursor from the same command and selectors. |

## Completing incomplete source

```sh
bin/fpas query complete app.fpasproj --file main.fpas --line 5 --column 18
bin/fpas query complete app.fpasproj --file main.fpas --stdin --offset 95 < main.fpas
bin/fpas query complete --stdin --offset 95 < main.fpas
```

Place the cursor after a dot, inside a member name or at the start of an argument.
FPAS can complete an unfinished expression. If an error prevents analysis from reaching the cursor, the query returns `failed`.

| Field | Meaning |
| --- | --- |
| `receiver` | Type whose accessible members FPAS lists. |
| `expectedType`, `argument` | Expected type when known, parameter index, name and passing mode. Candidates include compatible visible bindings. |
| `replace`, `prefix` | Identifier range and its text up to the cursor. An empty range marks an insertion point. |
| `beforeHash`, `expectedText` | File fingerprint and text to verify before editing. |
| `candidates` | Each entry has `name`, `kind`, `signature` and an `edit` with `file`, `startByte`, `endByte`, `expectedText` and `newText`. |
| `totalCount` | Prefix matches before `--limit` (1 to 1000, default 100). |

For a `var` argument, `newText` supplies the `var ` prefix if missing.
Arguments follow declaration order. Name all arguments after the first named argument.
Callable values use names from their static type.

Sources [completion command](../../../../src/fpas/compiler/compiler/cli/refactor/complete.fpas),
and [completion analysis](../../../../src/fpas/compiler/compiler/analysis/query/completion.fpas).

## Querying a checked type

```sh
bin/fpas query type app.fpasproj --file main.fpas --line 12 --column 17
bin/fpas query type fpas.workspace --file main.fpas --offset 120
bin/fpas query type --stdin --offset 42 < main.fpas
bin/fpas query type main.fpas --file main.fpas --line 12 --column 17
```

The result gives the checked `type` and the smallest typed `range` at the position.
For example, the subscript in `Items[0]` selects the type of `0`.
Generic bodies use their declared type parameters. Type names use import aliases from the selected file.

For a mismatch in `const`, `var` or `using const`, query the name for its declared type and the initializer for its expression type.
If the declaration omits a required type, FPAS can still infer a result from the initializer.

## Querying a definition

```sh
bin/fpas query definition fpas.workspace --symbol Demo.Read
bin/fpas query definition app.fpasproj --file main.fpas --line 12 --column 17
```

`range` identifies the selected use. `definition` identifies its declaration name. With `--symbol`, the ranges coincide.
FPAS follows bindings, parameters, captures, routines, methods and unit aliases.
Generic calls lead to the original routine. Compiler intrinsics without a source declaration return `not_found`.

For an [FPASM unit](../compiler/fpasm.md), locations retain the `.fpasm` suffix.
For [CPU variants](../compiler/fpasm.md#cpu-variants), `find` returns one symbol and `definition` selects the baseline.
Only these routines include `variants` and `variantDefinitions`. The two arrays pair feature sets with declaration ranges, starting with `"baseline"` in increasing requirement order.

## Inspecting a declaration

```sh
bin/fpas query inspect fpas.workspace --symbol Demo.Read
bin/fpas query inspect app.fpasproj --file main.fpas --line 12 --column 17
```

`inspect` adds three fields to the definition result.

| Field | Meaning |
| --- | --- |
| `signature` | Routine heading with generic parameters, or a binding declaration up to the initializer. |
| `documentation` | Adjacent preceding `//` comments without markers, with LF line endings. Absent comments give `null`. |
| `source` | Declaration text, `range` and `truncated`. Without a recorded extent, FPAS returns a line excerpt and sets the other two fields to `null`. |

Each text field ends on a character boundary within 4096 UTF-8 bytes before JSON escaping.
`signatureTruncated` and `documentationTruncated` mark shortened fields. Read the file at `definition` or `source.range` for the full text.

## Paging result lists

`refs`, `callers`, `callees`, `find` and the [JSON test catalog](testing.md#paging-the-test-catalog) share these fields.

| Field | Meaning |
| --- | --- |
| `totalCount` | Matching entries across all pages. |
| `snapshotId` | Identifies checked inputs, observed diagnostics and, for tests, the discovered catalog. |
| `nextCursor` | Opaque token for the next page, or `null` on the last page. |
| `truncated` | True when another page is available. |

Pass `nextCursor` as `--cursor`. Keep the working directory, path spellings, context and selectors unchanged.
You can change `--limit` (1 to 1000, default 100). Discard earlier pages on `stale_cursor`.

Paged queries list each site once in compiler analysis order.
`coverage.scope` is `loaded_sources`. Check `coverage.files` for the source paths and imported units that participated.

## Querying references

```sh
bin/fpas query refs fpas.workspace --symbol Demo.Read --limit 50
bin/fpas query refs app.fpasproj --file main.fpas --line 12 --column 17 --limit 50
```

`refs` adds `references` to the definition result. Each range identifies a bound use of the declaration.
To locate uses in FPAS code of a routine written in FPASM, pass its qualified name.

## Finding callers

```sh
bin/fpas query callers fpas.workspace --symbol Demo.Read --limit 50
bin/fpas query callers app.fpasproj --file main.fpas --line 12 --column 17 --limit 50
```

Each entry in `calls` gives the callee identifier `range` and its enclosing `caller` with `kind`, `qualifiedName` and `declaration`.
The caller can be a routine, closure, program body, global initializer or record field initializer.
A closure has a null name. Without an enclosing declaration, `caller` is `null`.

Only statically bound calls appear. Taking a routine as a value adds no call.
`coverage.unresolvedDynamicCallCount` counts explicit calls through callable values across all loaded sources.
The analysis excludes implicit compiler calls and library callbacks.

## Finding callees

```sh
bin/fpas query callees fpas.workspace --symbol Demo.Run --limit 50
bin/fpas query callees app.fpasproj --file main.fpas --line 12 --column 17 --limit 50
```

`calls` covers the selected routine and its contracts. Nested routines and closures own separate calls.

| Kind | `range` | `target` |
| --- | --- | --- |
| `direct` | Called identifier | Declaration range for further inspection |
| `dynamic` | Opening parenthesis | `null` |

`coverage.bodyAnalyzed` distinguishes a checked body from an unavailable one, such as an external routine.
Here `coverage.unresolvedDynamicCallCount` counts only dynamic sites in the selected body.

## Finding declarations by name

```sh
bin/fpas query find fpas.workspace --name ReadText --match exact
bin/fpas query find app.fpasproj --name Demo.Text.Read --match prefix --limit 20
```

`find` searches loaded routines, methods and bindings, including parameters.
Names accept ASCII letters, digits, underscores and dots. Match a short or qualified name literally with `exact` (default), `prefix` or `contains`.
Each entry in `matches` gives `kind`, source spelling in `name`, `qualifiedName` and `range`.
Use the position to inspect declarations with the same short name.

## Using partial results

If compilation fails, `type`, `find`, `inspect` and `refs` can still return a result with `status: "partial"` and `diagnostics`.
A result can come from a file with errors. Where available, `coverage.checkedFiles` lists files from completed checks without diagnostics.

- `type` includes the known type and range.
- `find` counts and pages only observed matches.
- `inspect` gives declaration details or candidate matches for an ambiguous symbol.
- `refs` covers only observed uses. An empty list cannot rule out uses in unchecked files.

Sources [query command](../../../../src/fpas/compiler/compiler/cli/refactor/query.fpas),
[symbols and references](../../../../src/fpas/compiler/compiler/analysis/query/symbols.fpas),
[type queries](../../../../src/fpas/compiler/compiler/analysis/query/types.fpas),
[source locations](../../../../src/fpas/compiler/compiler/analysis/query/locations.fpas),
[call graph](../../../../src/fpas/compiler/compiler/analysis/query/calls.fpas), and
[reports](../../../../src/fpas/compiler/compiler/cli/shared/queryreport.fpas).
