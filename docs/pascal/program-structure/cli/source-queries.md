# Checked source queries

Queries share the [compiler cache](../projects/projects.md#cache-directory) used by
`check` and semantic lint. Edits evaluated in memory do not persist analysis
for the proposed source.

Use `query definition` to follow an FPAS call into an [FPASM unit](../compiler/fpasm.md).
Use `query refs` with the qualified name to find callers in the checked project.
The source locations include the `.fpasm` suffix.
For [CPU variants](../compiler/fpasm.md#cpu-variants), `find` returns one symbol and `definition` points to the baseline.
The `variants` array starts with `"baseline"` and lists the other sets in order of increasing requirements.
The `variantDefinitions` array gives the corresponding name ranges in the same order.
Routines without variants omit both fields.

## Completing incomplete source

```sh
bin/fpas query complete app.fpasproj --file main.fpas --line 5 --column 18
bin/fpas query complete app.fpasproj --file main.fpas --stdin --offset 95 < main.fpas
bin/fpas query complete --stdin --offset 95 < main.fpas
```

Pass a source file, project, or workspace as the context, or omit the context with `--stdin`.
Place the cursor after a dot, within the member name, or at the start of an argument.
Pass `--file` as an absolute path or a path relative to the current directory.
Use either one-based `--line` and UTF-8 byte `--column` or zero-based UTF-8 byte `--offset`.
With `--stdin`, FPAS reads the selected file from standard input instead of disk.
A project or workspace context requires `--file` with `--stdin`.
For a source listed in a workspace project, FPAS selects the owning project.

For a member, the report includes the receiver and the accessible candidates.
Candidate entries give `name`, `kind`, `signature`, and a ready-to-apply `edit`
object with `file`, `startByte`, `endByte`, `expectedText`, and `newText`.
For `var` argument positions without a preceding `var` keyword, `newText` includes
the `var ` prefix. The report also includes `beforeHash` and `expectedText`.
For an argument, `expectedType` gives its checked type when known.
`argument` gives the parameter index, name, and passing mode.
After a named argument, completion at a positional argument uses the first
parameter that has no argument yet. Callable values use names from their static type.
The argument candidates include visible bindings that match the expected type.

`replace` gives the range of the identifier at the cursor.
An empty range marks an insertion point.
`prefix` gives the text from the start of the identifier to the cursor.
FPAS matches the prefix against candidate names using case-sensitive spelling.
`--limit` accepts values from 1 to 1000 and defaults to 100.
`totalCount` counts matches before the limit.

FPAS can resolve a completion before the rest of the expression is present.
If a compiler error prevents it from reaching the cursor, the report has
`status: "failed"` and includes the diagnostics.

| `status` | Exit code | Meaning |
| --- | ---: | --- |
| `ok` | 0 | FPAS resolved the completion. The candidate list may be empty. |
| `not_found` | 1 | The cursor is outside a supported completion position. |
| `file_not_analyzed` | 1 | The context did not load the selected file. |
| `source_changed` | 1 | FPAS read different contents for the selected file. Retry the query. |
| `failed` | 1 | FPAS could not complete the analysis. |
| `invalid_position` | 2 | The cursor is outside the source. |
| `usage_error` | 2 | A context or completion option is invalid. |

Sources [completion command](../../../../src/fpas/compiler/compiler/cli/refactor/complete.fpas),
and [completion analysis](../../../../src/fpas/compiler/compiler/analysis/query/completion.fpas).

## Querying a checked type

```sh
bin/fpas query type app.fpasproj --file main.fpas --line 12 --column 17
bin/fpas query type fpas.workspace --file main.fpas --offset 120
bin/fpas query type --stdin --offset 42 < main.fpas
bin/fpas query type main.fpas --file main.fpas --line 12 --column 17
```

Use a program source, `.fpasproj`, or `.workspace` as the analysis context, or
omit the context with `--stdin`. The context and `--file` each accept an
absolute path or a path relative to the current directory. Pass either
`--line` and `--column` or zero-based UTF-8 byte `--offset`. The query uses the
same analysis and unit resolution as `check`, including source units loaded by
the context. The command writes its JSON report to stdout and leaves the
sources unchanged.

The result selects the smallest available typed range that covers the position
in an expression or a `const`, `var`, or `using const` declaration name. A
position on the subscript inside `Items[0]` reports the type of `0`. Querying a
generic body uses the type parameters from the declaration's checked context.

For a binding with a type mismatch, query the name for its declared type.
Query the initializer for the expression type. The result uses import aliases from the selected file.
When the binding lacks a type, the name can still have a result if the initializer determines its type.
The declaration still requires an explicit type.

On a compilation error, read stdout even when the command exits with status 1.
A `partial` result includes `type`, `range` and `diagnostics`.
If errors prevent the compiler from determining the type, the result is `failed` with diagnostics.

Results use one JSON document with `version: 1`, `positionEncoding: "utf-8"`,
and `status`. On `ok`, `type` is the checked type and `range` contains `file`,
`line`, `column`, `endLine`, `endColumn`, `startByte`, and `endByte`. Lines and
UTF-8 byte columns count from one. Byte offsets count from zero. Range ends
are exclusive.

| Status | Exit | Meaning |
| --- | --- | --- |
| `ok` | 0 | The query completed and returned its result. |
| `not_found` | 1 | The loaded source has no supported result at the position or `--symbol`. |
| `ambiguous` | 1 | Multiple declarations match `--symbol`. Read `matches` to select a qualified name or add `--file`. |
| `not_callable_target` | 1 | `query callers` or `query callees` resolved a symbol that is not a named routine. |
| `partial` | 1 | A `type`, `find`, `inspect`, or `refs` query returned results with compiler errors. Read `diagnostics` and any `coverage` fields. |
| `file_not_analyzed` | 1 | The selected context did not load the named source path. |
| `source_changed` | 1 | The same source was read with different contents during analysis. Retry the query. |
| `stale_cursor` | 1 | The input snapshot changed or can no longer be checked. Start with a fresh first page. |
| `failed` | 1 | Analysis failed. Read `diagnostics` using the [compiler diagnostic format](diagnostics.md). |
| `invalid_position`, `usage_error` | 2 | Correct the location or command arguments using `message`. |
| `invalid_cursor` | 2 | Use the cursor from the same command and selectors. |

## Querying a definition

```sh
bin/fpas query definition fpas.workspace --symbol Demo.Read
bin/fpas query definition app.fpasproj --file main.fpas --line 12 --column 17
```

Select a target in one of two ways:

- Pass `--symbol NAME` with a short or qualified declaration name (case-sensitive). Add `--file PATH` to restrict matches to one source file.
- Pass `--file PATH --line N --column N` with a one-based line and UTF-8 byte column.

Do not combine `--symbol` with `--line` or `--column`. If multiple declarations match `--symbol`, the command exits with status `1` and returns `status: "ambiguous"` with up to 20 candidate `matches`, `totalCount`, and `truncated`.

A successful result contains `range` for the selected identifier and `definition` for the declaration name, with the same file, line, column, and byte-offset fields in both spans. When `--symbol` selects a declaration, `range` equals `definition`.

The query follows local and global bindings, parameters, captures, routines,
and record methods. It resolves a qualified routine through its unit alias and
locates a generic call at the original routine declaration. The shared query
statuses apply. Positions with no supported source declaration, such as a
compiler intrinsic, return `not_found`.

## Inspecting a declaration

```sh
bin/fpas query inspect fpas.workspace --symbol Demo.Read
bin/fpas query inspect app.fpasproj --file main.fpas --line 12 --column 17
```

`query inspect` uses the same context, selectors, and name resolution as
`query definition`. It adds declaration details and can return
[partial results](#using-partial-results).

| Field | Meaning |
| --- | --- |
| `signature` | Source heading for a routine or the declaration of a named `const`, `var`, or `using const` binding up to its initializer. Generic routines keep their declared type parameters. |
| `documentation` | Adjacent `//` comments immediately above the declaration. Comment markers are removed and line endings become LF. It is `null` when no comments are attached. |
| `source` | Exact declaration text, its `range`, and a `truncated` flag. For parameters and other bindings without a recorded declaration extent, this gives a source-line excerpt with `signature` and `documentation` set to `null`. |

Each text field is limited to 4096 UTF-8 bytes before JSON escaping. An excerpt
ends at a UTF-8 character boundary. `signatureTruncated` and
`documentationTruncated` appear when their respective fields are shortened.
Read `definition` or `source.range` to open the underlying file.

## Paging result lists

Use `--limit N` to set the page size from 1 to 1000 (default 100). The
`query refs`, `query callers`, `query callees` and `query find` results, and the
[JSON test catalog](testing.md#paging-the-test-catalog), share these fields.

| Field | Meaning |
| --- | --- |
| `totalCount` | Number of matching entries across all pages. |
| `snapshotId` | Identifier for the checked inputs and, for tests, the discovered catalog. It stays the same across pages. |
| `nextCursor` | Opaque token for the next page. A value of `null` marks the last page. |
| `truncated` | True when a subsequent page is available. |

Pass `nextCursor` back as `--cursor` with the same context and selectors.
You can change the page size. Keep the working directory and path spellings
consistent. Each page validates the current inputs. A partial `query find` page
can have a `nextCursor`. Its snapshot identifies the observed inputs and diagnostics.
On `stale_cursor`, discard the accumulated pages and start again without `--cursor`.

## Querying references

```sh
bin/fpas query refs fpas.workspace --symbol Demo.Read --limit 50
bin/fpas query refs app.fpasproj --file main.fpas --line 12 --column 17 --limit 50
```

Select a declaration with `--symbol` (and optional `--file`) or with `--file`, `--line`, and `--column`. The JSON result includes the selected `range`, its
`definition`, and `references` to that declaration. Each reference is a source
span for a bound identifier use, included once in compiler analysis order.
The same symbol kinds are supported as for `query definition`.

`coverage.files` lists the source paths loaded by this check, including imported
units. `coverage.scope` is `loaded_sources`. Use this list to check whether
the source files you care about participated in the search.

A resolved declaration with zero uses returns `ok` with an empty array.
Use `--cursor` to continue through the distinct uses in the checked scope.

## Finding callers

```sh
bin/fpas query callers fpas.workspace --symbol Demo.Read --limit 50
bin/fpas query callers app.fpasproj --file main.fpas --line 12 --column 17 --limit 50
```

Select a named routine with `--symbol` (and optional `--file`) or with `--file`, `--line`, and `--column`. Each entry in `calls` gives the callee identifier
`range` and its enclosing `caller` with `kind`, `qualifiedName`, and `declaration`.
The caller can be a routine, closure, program body, global initializer, or
record field initializer. For closures, `qualifiedName` is `null`. The
`caller` itself is `null` when the compiler has no enclosing source declaration.

Results include statically bound calls once per source site in compiler analysis
order. Taking a routine as a value adds no call.
`coverage.unresolvedDynamicCallCount` counts distinct explicit invocations
through callable values across the loaded sources. Their runtime targets
remain unknown to this query. Implicit compiler-generated calls and library
callbacks are outside this analysis.

The definition, coverage files, and paging fields follow `query refs`.
A routine with no statically bound calls returns `ok` and an empty `calls` array.

## Finding callees

```sh
bin/fpas query callees fpas.workspace --symbol Demo.Run --limit 50
bin/fpas query callees app.fpasproj --file main.fpas --line 12 --column 17 --limit 50
```

Select a named routine with `--symbol` (and optional `--file`) or with `--file`, `--line`, and `--column`. The `calls` array lists direct calls to loaded declarations
and explicit indirect calls owned by the selected routine, including calls in
its contracts. A `direct` entry gives a `range` for the called identifier and
a `target` range for its declaration.
A `dynamic` entry marks the opening parenthesis of the call and has
`target: null`. Nested routines and closures own their own calls.

`coverage.bodyAnalyzed` distinguishes an inspected body from a declaration
without available FPAS source, such as an external routine. The count
`coverage.unresolvedDynamicCallCount` applies to the selected body.
`totalCount` includes direct and dynamic sites before `--limit` is applied.
Sites appear once in compiler analysis order. Follow a direct entry's
`target` with another `query callees` or `query inspect` to explore it.

## Finding declarations by name

```sh
bin/fpas query find fpas.workspace --name ReadText --match exact
bin/fpas query find app.fpasproj --name Demo.Text.Read --match prefix --limit 20
```

`query find` checks a program source, `.fpasproj`, or `.workspace` and searches its loaded
sources for routines, record methods, and bindings, including parameters.
Search names use ASCII letters, digits, underscores, and dots. `--match` uses
case-sensitive literal matching against short and qualified names. It accepts
`exact` (the default), `prefix`, and `contains`.

`matches` lists each distinct declaration once in compiler analysis order.
Each entry includes `kind`, its source-spelled `name`, its compiler-qualified
`qualifiedName`, and `range`. Use the range's file, line, and column with
`query definition`, `query inspect`, or `query refs`. Equal short names retain
their own source locations. The coverage files and paging fields follow
`query refs`. If analysis succeeds, an empty search reports `ok` and `matches: []`.

## Using partial results

If analysis stops with errors, `query find`, `query inspect`, and `query refs` return
`status: "partial"` when they have a result. The report includes the
[compiler diagnostics](diagnostics.md) and exits with status 1.
Read stdout even when the exit status is 1.

- `coverage.files` lists the source files reached by the checks.
- `coverage.checkedFiles` lists the files covered by completed project checks
  without diagnostics.
- `query find` lists observed matches. Its count and cursor cover those matches.
- `query inspect` returns the observed declaration details. If a symbol
  matches several observed declarations, it returns the candidate `matches`.
- `query refs` lists the observed references. An empty list
  with `partial` status covers only the source that the compiler reached.

An observed declaration can come from a project with errors.
A symbol can have more matches in files that analysis did not reach.
If analysis cannot resolve the request, the report uses `status: "failed"`.

## Analysis context

Each query analyzes one source snapshot and reads its results from the semantic
model. The snapshot contains the selected source, project, or workspace and its
loaded dependencies. Cursors identify the observed inputs and diagnostics. An
edit to those inputs invalidates the cursor and requires a fresh first page.

Sources [query command](../../../../src/fpas/compiler/compiler/cli/refactor/query.fpas),
[symbols and references](../../../../src/fpas/compiler/compiler/analysis/query/symbols.fpas),
[type queries](../../../../src/fpas/compiler/compiler/analysis/query/types.fpas),
[source locations](../../../../src/fpas/compiler/compiler/analysis/query/locations.fpas),
[call graph](../../../../src/fpas/compiler/compiler/analysis/query/calls.fpas), and
[reports](../../../../src/fpas/compiler/compiler/cli/shared/queryreport.fpas).
