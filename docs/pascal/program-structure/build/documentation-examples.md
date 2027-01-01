# Documentation examples

The compiler conformance suite reads Pascal and FPASM code fences under
`docs/pascal/`. It checks formatting with `fpas fmt --check` and builds each
program. A failure identifies the Markdown file and example line.

The same checks run on the [FPAS skill](../../../../.agents/skills/fpas/SKILL.md) and the [FPASM skill](../../../../.agents/skills/fpasm/SKILL.md).
Each `SKILL.md` must fit in 18,000 Unicode scalars, including the front matter and examples. Count each line break as one character.
Both skills need a runnable program. The FPASM skill also needs a kernel unit.
Use `--filter DocumentationLanguageSkills` to check only these examples and the size limit.

```sh
bin/fpas test --filter Documentation tests/fpas/compiler/unit/compiler-tests.fpasproj
```

The same checks run with the full compiler test project or `fpas.workspace`.
The [example runner](../../../../tests/fpas/compiler/conformance/documentation/execution.fpas)
puts the SDK directory first on the library search path of each child process.
This lets desktop tests load the CUI library that ships with the compiler.

## Fence labels

| Label | Check |
| --- | --- |
| `pascal` | Build a complete program or check a complete unit. |
| `fpasm` | Format and check a complete kernel unit. A `pascal run` program on the same page can call it. |
| `pascal fragment=NAME` | Place a fragment in the named context, then format-check and build the program. |
| `pascal run` | Build and run a complete program. Require exit status zero, empty standard error, and the expected standard output. |
| `pascal test` | Run an annotated test unit through `fpas test`. |
| `text stdout` | Supply exact output for the preceding `pascal run` fence, before the next Pascal fence. |

Use the [named contexts](../../../../tests/fpas/compiler/conformance/documentation/contexts.fpas)
to supply imports, declarations, or setup for fragments. Indent body fragments
as they appear inside a program. The test inserts the excerpt with its
original indentation.

The UI examples use two body contexts with string messages.
See the [desktop imports](../../std/ui/gui/README.md#example-context) for `gui-view`
and the [terminal imports](../../std/ui/tui/README.md#example-context) for `tui-view`.
Both declare `type View = Views.View of [string];`.

Put companion units on the same Markdown page as the program that imports
them. The test writes a unit to the path derived from its qualified name.
For example, `App.Math` becomes `app/math.fpas`. A kernel named `Search` becomes `search.fpasm`. See the
[program and unit example](../projects/units.md#programs-and-units).

Use the [native formatter](../cli/formatting.md) for all Pascal fences. Leave one blank
line before and after the closing `end program;` or `end unit;` in a complete
source fence. The harness tests copies in scratch directories.
The test runner sorts pages by name in each directory. It checks up to 12 pages per test case.
For large directories, each case uses the path of its first page as its name.

Mark programs for execution when they have deterministic output and need no
external files or services. For example, the
[hello program](../../getting-started/hello-world.md) compares one line of output.
Build-only examples may describe operating system or application setup in prose.
Use a `text` fence for pseudo-code or a deliberately invalid illustration.

## Widget coverage

The [widget coverage test](../../../../tests/fpas/compiler/conformance/documentation/widgets.fpas)
parses each public desktop and terminal View enum.
Each constructor needs a page in the host's `widgets/` directory, a widget image,
a Pascal example and links from the host index and [inventory](../../std/ui/inventory.md).
Add one [behavior matrix](../../std/ui/behavior.md) row for each constructor.
Link the test procedure by name. Give a terminal decision and its reason.
Link a terminal test for each supported or adapted task. Run those tests separately.
Name the page after the lowercase constructor. Use `View` as the type alias in the example.
The test checks the parsed member name. The example suite builds the code separately.
Check focus, keyboard and pointer behavior with the SDK host tests.

## Sources

- [Markdown fence reader](../../../../tests/fpas/compiler/conformance/documentation/fences.fpas)
- [Fragment contexts](../../../../tests/fpas/compiler/conformance/documentation/contexts.fpas)
- [Documentation conformance tests](../../../../tests/fpas/compiler/conformance/documentation/examples.fpas)
- [Compiler tests](compiler-tests.md)
