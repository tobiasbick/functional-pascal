# Compiler diagnostics

`check` and `build` use the same source and project checks.
Builds prepare the project's or workspace's
images before publishing them. A failure while publishing an artifact uses
phase `output` and identifies the affected path.

```sh
bin/fpas check --json main.fpas
bin/fpas build --json main.fpas ./main
bin/fpas check --max-diagnostics=1 main.fpas
```

Both commands can continue after `=` in a binding declaration, `&&` in source,
a missing semicolon at a clear statement boundary, or a terminal `end.`.
The compiler uses each correction during analysis and reports an edit to the
original source. A missing semicolon produces a zero-width insertion after
the preceding token, before whitespace or a comment. The `end.` edit applies
when only whitespace or comments follow the period. Other errors end analysis
and join the same report. Artifact publication requires an error-free analysis.

`--max-diagnostics` accepts limits from `1` to `50` and defaults to `8`.
The limit bounds the command report. An incremental workspace check still
reports the result of each project when its diagnostics reach the limit.
JSON includes `limitReached: true` when analysis reaches the limit or
the combined report omits diagnostics. Text output includes a note.

In text mode, diagnostics go to stderr. A successful check with progress off produces no output.
On a color terminal, the severity and code precede the message. The next line shows the source location.
Set `NO_COLOR` or redirect stderr to keep the plain `file:line:column: error CODE: message` format.
A source excerpt, help and related
locations follow when available. Source excerpts escape non-ASCII bytes
and control characters so the marker aligns with the displayed text.
Text and JSON diagnostics use absolute paths for source locations and fixes.

JSON mode writes one UTF-8 document to stdout with `version: 1`,
`positionEncoding: "utf-8"` and a `diagnostics` array. The array is empty on
success. A diagnostic has `severity`, `code`, `phase` and `message`. Optional
fields depend on the error:

- `file` identifies an affected source, manifest, input or output path.
  Source locations use one-based `line` and `column` in UTF-8 bytes.
  A range adds `endLine`, `endColumn` and zero-based `startByte` and
  `endByte`. End coordinates and offsets are exclusive. An empty range
  points to an insertion site or a position without a known token extent.
- `expectation` describes the compiler's rule using `kind`, `expected` and
  `found`. `argument` identifies a call argument using its one-based `index`,
  the parameter name when available, and the expected passing `mode`.
  An unknown named argument reports `FP3108` with `kind: "parameter-name"`
  and up to eight declared parameter names in signature order. Instance calls
  list only explicit parameters. Use the signature to pick the intended name.
- For calls with a resolved callable type, `call.signature` shows the explicit parameters.
  `call.provided` and `call.missing` list parameter names in declaration order.
  A supplied value can still have the wrong type. An unnamed parameter uses a position such as `#1`.
  Check `related` for the declaration when available.
  For a duplicate or unknown argument, correct that argument before you add a missing value.
- `help` describes the current FPAS syntax or a way to resolve the problem.
  `related` lists other relevant locations and their messages.
- `excerpt` contains up to 120 bytes of source text when the excerpt is valid UTF-8.
  `excerptStartByte` gives its zero-based offset in the file. The excerpt can start in the middle of a line.
- `docs` gives the offline command for the diagnostic code.
  `suggestions` lists possible spellings. Check the declaration and scope before you select one.
- `fixes` contains local corrections with `applicability: "machine-applicable"`.
  Each edit includes `file`, `startByte`, `endByte`, `expectedText` and `newText`.
  Compare the source slice to `expectedText` before editing and run `fpas check`
  again after applying the edit.

Both formats use exit status `0` for success, `1` for compilation or I/O
errors and `2` for invalid arguments. `--help` prints text help.

See [example diagnostics and corrections](../../tools/corrections.md).

## Check a local binding

With `uses Std.Io.Fs as Fs;`, the initializer in `const Found: boolean := Fs.Exists('x');` returns a result.
The compiler reports `FP3100` with `expected boolean, found result of [boolean, Fs.IoError]`.
In JSON, read `expectation.expected` for the list of expected types and `expectation.found` for the expression type.

If you pass this binding directly to a generic parameter, type inference can also report `FP3021`.
A note points to the initializer when the binding supplies the failed type parameter.
In JSON, read `related` for the location. Correct `FP3100` first and check the call again.

If you omit the type in `const Found := Fs.Exists('x');`, the compiler still reports `FP1300`.
When it can determine a type that you can write in this file, it shows the corrected declaration in `help`.

```text
const Found: result of [boolean, Fs.IoError] := Fs.Exists('x');
```

The `binding-type` expectation lists the suggested type. The edit in `fixes` inserts only the missing annotation.
Use `fpas check --fix --dry-run` to preview edits. An unresolved initializer has no automatic correction.
Use [query type](source-queries.md) to inspect a checked expression in a file with errors.

## Explain a diagnostic

```sh
fpas doc FP3001
fpas doc FP5206 --json
fpas doc FP1201
fpas doc FP5103
fpas doc common-errors
```

Copy the code from the compiler or runtime message. The explanation gives common
causes, a short example, and a way to fix the problem. Read the original message
to identify the exact cause for codes that cover more than one condition.

The command accepts `FP` codes without ASCII case. In JSON, read Markdown from
`document.content`. An unknown code reports `not_found` with exit status `1`.
The explanations are available without installed SDK source files.
For manifest fields, use `fpas doc projects`. An `FP1201` diagnostic for an unknown field keeps the field name in `message`.
Read `help` for a corrective action. For a failed `Unwrap`, read the reported value.
If a child executable is missing, compare the requested name with the working directory and resolved path.
See [common errors](../../agents/common-errors.md) and [test directories](terminal-testing.md#a-separate-test-directory).
See the [diagnostic help catalog](../../../../src/fpas/compiler/compiler/cli/docs/diagnostics.fpas)
and [semantic diagnostic help](../../../../src/fpas/compiler/compiler/cli/docs/semanticdiagnostics.fpas).

## Diagnostic codes

The [code registry](../../../../src/fpas/compiler/compiler/source/diagnosticcodes.fpas) defines the public FP codes and CLI usage codes.
Import it as `Codes` and use the named constant at the diagnostic site.
Add an FP code to this table and the offline help catalog. Add a CLI usage code to the [CLI guide](cli.md).
The standalone runtime keeps [static messages](../../../../src/fpas/runtime/native/runtime/diagnostics/messages.fpas) separate from the compiler.
Stage 1 uses the same diagnostic registry as the native compiler.

Compiler and CLI diagnostic codes are listed here. See the
[Native compiler guide](../compiler/native-compiler.md) for code generation.

| Code | Phase | Meaning |
| --- | --- | --- |
| `FP0001` | `usage` | Invalid CLI arguments in a JSON response |
| `FP0002` | `command` | CLI command failed without a source diagnostic |
| `FP1001` | `input` or `toolchain` | FPAS could not read an input or locate a required SDK file |
| `FP1101` | `lex` | Invalid UTF-8 source encoding |
| `FP1102` | `lex` | Unterminated quoted string |
| `FP1103` | `lex` | Invalid character, operator or directive |
| `FP1104` | `lex` | Invalid numeric or character-code syntax |
| `FP1110` | `lex` | Invalid compiler directive or condition |
| `FP1111` | `lex` | An active `#error` directive reported its message |
| `FP1201` | `project` | Invalid manifest, project graph or workspace plan |
| `FP1300` | `parse` | Unexpected token or invalid declaration or statement syntax |
| `FP1301` | `test` | Saved test build unavailable or out of date. Run `fpas test PROJECT` to refresh it. |
| `FP2101` | `parse` | Expected syntax, including missing closer |
| `FP3000` | `compile` | Other compile-time failure |
| `FP3001` | `compile` | Duplicate name or shadowing conflict |
| `FP3002` | `compile` | Unknown or inaccessible unit |
| `FP3003` | `compile` | Unknown name in the current scope |
| `FP3004` | `compile` | Unknown type |
| `FP3005` | `compile` | Unknown member or missing export |
| `FP3006` | `compile` | Circular unit import |
| `FP3010` | `compile` | Missing required record field |
| `FP3011` | `compile` | Unknown field in a constructor or update |
| `FP3012` | `compile` | Duplicate field initializer |
| `FP3013` | `compile` | Invalid record constructor or update |
| `FP3014` | `compile` | Access to a private record member from outside the declaring unit |
| `FP3015` | `compile` | Wrong receiver for a static or instance method |
| `FP3016` | `compile` | Invalid array generator callback |
| `FP3017` | `compile` | Invalid variant payload |
| `FP3018` | `compile` | Built-in operation does not support this receiver |
| `FP3019` | `compile` | Missing call parentheses |
| `FP3020` | `compile` | Wrong number of type arguments |
| `FP3021` | `compile` | Type argument does not satisfy a constraint |
| `FP3022` | `compile` | Cannot infer a type argument |
| `FP3023` | `compile` | Generic instantiation depth exceeded |
| `FP3024` | `compile` | Invalid recursive type |
| `FP3025` | `compile` | Invalid fixed array length |
| `FP3026` | `compile` | Invalid subrange |
| `FP3027` | `compile` | Invalid constraint declaration |
| `FP3028` | `compile` | Invalid dictionary key type |
| `FP3030` | `compile` | Function can exit without a result |
| `FP3031` | `compile` | Return statement supplies or omits a value incorrectly |
| `FP3032` | `compile` | Procedure call used as a value |
| `FP3033` | `compile` | Conversion needs cast syntax |
| `FP3034` | `compile` | Value is not callable |
| `FP3035` | `compile` | Mixed logical operators need parentheses |
| `FP3036` | `compile` | Shift count outside the integer width |
| `FP3037` | `compile` | Invalid loop counter or collection |
| `FP3038` | `compile` | Loop control outside a loop |
| `FP3039` | `compile` | Assignment or var argument needs writable storage |
| `FP3040` | `compile` | Unused function result |
| `FP3041` | `check` | Unsafe or unprovable global initialization dependency |
| `FP3042` | `compile` | Character literal needs one Unicode scalar |
| `FP3050` | `compile` | Invalid pattern binding |
| `FP3051` | `compile` | Unsupported pattern subject |
| `FP3052` | `compile` | Earlier arm covers this case label |
| `FP3053` | `compile` | Missing branch or invalid fallback |
| `FP3054` | `compile` | Invalid pattern label or payload |
| `FP3060` | `compile` | Resource passed by var |
| `FP3061` | `compile` | Mutable capture or escape of a nonescaping callback |
| `FP3062` | `compile` | Overlapping borrows |
| `FP3063` | `compile` | Direct call to a release procedure |
| `FP3064` | `compile` | Invalid resource copy or move |
| `FP3065` | `compile` | Owned pattern payload |
| `FP3066` | `compile` | Invalid resource binding or lifetime |
| `FP3070` | `compile` | Forbidden parallel operation |
| `FP3071` | `compile` | Indirect use of array.GenerateParallel |
| `FP3072` | `compile` | Parallel dependency cycle |
| `FP3073` | `compile` | Host I/O, raw memory, an atomic operation, a span write or a global write in a contract |
| `FP3074` | `compile` | Procedure postcondition names a result |
| `FP3075` | `compile` | Parallel initializer captures a mutable binding or resource |
| `FP3076` | `check` | A [pure function](../../language/functions/pure.md) uses a forbidden operation, value or capture. Follow the call path or check the named callback parameter and argument. |
| `FP3077` | `compile` | Invalid pure declaration or `var` parameter on a pure function |
| `FP3080` | `compile` | Invalid annotation argument |
| `FP3081` | `compile` | Unknown annotation element |
| `FP3082` | `compile` | Duplicate annotation or argument |
| `FP3083` | `compile` | Missing annotation element |
| `FP3084` | `compile` | Invalid argument binding target |
| `FP3085` | `compile` | Unknown annotation type |
| `FP3086` | `compile` | Invalid runtime annotation |
| `FP3087` | `compile` | Invalid reflection argument |
| `FP3088` | `compile` | Invalid annotation policy or target |
| `FP3090` | `compile` | Invalid C library declaration or reference |
| `FP3091` | `compile` | Invalid external routine declaration |
| `FP3092` | `compile` | Unsupported C representation |
| `FP3093` | `compile` | Invalid C operation |
| `FP3094` | `compile` | Invalid C callback |
| `FP3095` | `compile` | Operation unavailable on the selected target |
| `FP3100` | `compile` | Value or operand type mismatch |
| `FP3101` | `check` | Argument type mismatch |
| `FP3102` | `compile` | Missing required arguments or payload fields |
| `FP3103` | `compile` | Extra arguments |
| `FP3104` | `compile` | Duplicate argument or payload field |
| `FP3105` | `compile` | Arguments must follow declaration order. Put positional arguments before named arguments. |
| `FP3107` | `check` | Argument passing mode mismatch |
| `FP3108` | `check` | Unknown named argument |
| `FP3201` | `check` | Invalid [FPASM](../compiler/fpasm.md) declaration, feature set or signature |
| `FP3202` | `check` | Invalid block, control flow or register definition |
| `FP3203` | `check` | Invalid FPASM instruction, feature requirement, operand, literal or result type |
| `FP3204` | `check` | Invalid span access, element type, argument mode or atomic cell operand |
| `FP3301` | `output` | Could not write or publish an executable |
| `FP3401` | `fix` | Could not verify or apply the selected corrections |
| `FP3501` | `format` | Source formatting differs from the checked rules |
| `FP3502` | `format` | Formatting would change syntax, tokens, comments, or target regions |
| `FP3503` | `format` | The formatter could not safely replace the source file |
| `FP5101` | Runtime | Invalid value, range, arithmetic operation, or conversion |
| `FP5102` | Runtime | Native borrow conflict |
| `FP5103` | Runtime | Program panic or failed Unwrap |
| `FP5104` | Runtime | A precondition or postcondition evaluated to false |
| `FP5106` | Runtime | An assertion failed outside the structured test report |
| `FP5108` | Runtime | Stack overflow |
| `FP5203` | Runtime | Could not load a C library or resolve an imported symbol |
| `FP5206` | Runtime | A native operation or value violated its contract |
| `FP9001` | `lower` | Internal compiler error after a successful semantic check |

`check` and `build` report the same language diagnostics. `FP9001` shows a
compiler defect: the semantic check accepted code that the compiler cannot
build. Report the source that causes it.

`FP3001` marks a name that conflicts with another declaration.
For example, a parameter named `Start` conflicts with a routine named `Start` even if the routine appears later in the unit.
The text output shows the other location in a note. In JSON, read `related` for the location and `help` for the rename hint.
Built-in names have no source location. Rename one declaration and update its references.

See the [diagnostic type](../../../../src/fpas/compiler/compiler/source/diagnostics.fpas) and [JSON writer](../../../../src/fpas/compiler/compiler/source/diagnostics/json.fpas).
