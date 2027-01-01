# Common FPAS errors

Read the first diagnostic with its source line. Run `fpas doc FP1201` with the reported code.
Use `fpas check --json FILE` for a structured report. Keep the exit status and the complete diagnostic.
Use `docs` for an offline explanation. Check `suggestions` against visible declarations.
Only apply edits from `fixes` with `applicability: "machine-applicable"` after you verify `expectedText`.
Use the file byte offsets for edits. The displayed `excerpt` can be shorter than the source line.
If a build fails, fix it before you run the executable. An old file can still exist.

For a call error, compare `call.provided` and `call.missing` with `call.signature`.
For example, if `Combine(1, Left := 2)` binds `Left` twice, check whether you meant `Combine(1, Right := 2)`.
Use `and`, `or` and `<>` in place of `&&`, `||` and `!=`. Check the suggested edits.

Use the [diagnostic code table](../program-structure/cli/diagnostics.md#diagnostic-codes) to identify the failed rule.
`FP3021` can follow a binding type error. Fix the initializer first and check again.
For `FP5104`, inspect the failed `requires` or `ensures` clause and the values at the call boundary.

## Project and workspace errors

| Symptom | Cause and correction |
| --- | --- |
| `Unknown project field sources` | Remove the file list. For `tests/smoke.fpas` with `unit Tests.Smoke;`, use `"namespaces": ["Tests"]` and set `root` to the parent of `tests/`. |
| A tests project rejects `entry` | Omit `entry` and `entries` for annotated units. Use `entries` only for standalone test programs. |
| An import fails although both projects are in the workspace | Add the library to the consumer's `references` and the unit to the library's `exports`. |
| A namespace has two owners | Give each namespace and its descendants to one project. Move common units to a shared library. |
| `--project` cannot find a project | Pass its exact `name` from the manifest. Use its path directly if two members share the name. |
| A workspace reports duplicate paths | Remove the repeated member. Paths such as `app.fpasproj` and `./app.fpasproj` identify the same file. |

Read `fpas doc projects` for a working example. Use `fpas doc projects --json` for the structural schemas.
In a JSON check report, read both `diagnostics[].message` and `diagnostics[].help` when present.
The message identifies the invalid field. The help gives a correction and the relevant guide.

## Syntax and types

| Failing construct | Correction | Reason |
| --- | --- | --- |
| `uses Std.Console;` | `uses Std.Console as Console;` | Every import needs an alias. |
| `Console.WriteLine('ok');` | `Console.WriteLn('ok');` | Names are case-sensitive. Check `fpas doc Std.Console`. |
| `panic Message;` | `panic(Message);` | Enclose the entire string expression in parentheses. |
| `const Count: int64 := '3';` | `const Count: int64 := 3;` | A string does not convert to a number implicitly. Parse user text with `Std.Text.Parse`. |
| `const N: uint64 := Signed;` for an `int64` | Check `Signed >= 0` before `cast Signed as uint64`. | Out-of-range casts fail at runtime. |
| `const Empty := [];` | `const Empty: array of string := [];` | Supply the element type when there are no elements to infer it from. |
| `array<string>` | `array of string` | Use `of` for type arguments. For multiple arguments, use `dict of string to int64` or a generic such as `Mvu.Session of [int64, int64, string, string]`. |
| `@Tag()` | `@Tag` | Omit parentheses when an annotation has no arguments. |
| `@Tag(Name = 'Example')` | `@Tag(Name := 'Example')` | Use the same named argument syntax as a call. |
| `X with ()` | `X` | A record update requires at least one field assignment. |
| `of [T: Numeric and Printable]` | `of [T]` | Put `where T: Numeric, Printable;` on its own line after the routine heading or inside the type before its members. |
| `where T: Numeric, Numeric;` | `where T: Numeric;` | List each constraint once per parameter. |
| `Box of int64` | `Box of [int64]` | Enclose every generic argument list in square brackets. |
| `Add(Left := 1, 2)` | `Add(Left := 1, Right := 2)` | After the first named argument, name all remaining arguments. |
| `Add(Right := 2, Left := 1)` | `Add(1, Right := 2)` | Use declaration order. |
| `'A'#10'B'` | `'A' + #10 + 'B'` | Join string literals and character codes with `+`. |
| `end; end program;` | `end program;` | Close the main block and program together. |
| `repeat Step(); until Done;` | `repeat Step(); end repeat until Done;` | Name the loop before the exit test. |
| `result of [int64]` | `result of [int64, Problem]` | Supply exactly two types for success and failure. |
| `[:1: 2]` | `[1: 2]` | Reserve the leading colon for the empty dictionary `[:]`. |
| `Advance(State);` for a procedure with a writable parameter | `Advance(var State);` | Supply a writable variable and mark the argument with `var`. |
| `ReadCount();` for a function | `discard ReadCount();` | Consume the result, even if the caller does not need it. |
| `var Response: Response := ...` | Give the binding a distinct name such as `Reply`. | A binding cannot hide a visible declaration. |

## C interop errors

| Diagnostic | Cause and correction |
| --- | --- |
| `FP3090` | Declare the library in the same program or unit as the `external` binding. Check the base name or the file names for each operating system. |
| `FP3093` | A C operation has an invalid form or operand. Call `C.Callback`, `C.Element`, and `C.Available` directly and match each operand type. |
| `FP3092` (C field address) | Taking `Pointer.Field` requires a field of a `@C.Layout` record pointer. Bit-fields have no address. |
| `unused-library` (`fpas lint`) | No `external` binding in the same file references the `library` declaration. Remove it. Raw C operations do not need a `library`. |

See `fpas doc FP3090`, `fpas doc FP3092`, or `fpas doc FP3093`.

## Look up a missing member

Search the relevant namespace before choosing a spelling. Read the signature, including parameter types and passing modes.

```sh
fpas doc --search Button --scope Std.Ui.Gui
fpas doc Std.Ui.Gui.Views.View.Button
fpas doc Std.Test.Gui.Session.Paint
```

`View.Button` is a variant of the generic `View` type. Include `View` between the unit and the variant in a lookup.
The short name `Button` alone can refer to the console mouse button type.
Declare a concrete type such as `type View = Views.View of [string];`.
Pass a string message to this version of the button. See `fpas doc gui` for a complete program with boolean messages.

## Options, results, and ownership

- An `option of [T]` has `Some` and `None`. A `result of [T, E]` has `Ok` and `Error`.
- Cover every variant in `case`. In a payload pattern, specify the binding and type, for example `when Some(const Count: int64):`.
- Use `try` only inside a routine with a compatible return type. Otherwise handle the error locally.
- If `Unwrap` reports `FP5103`, inspect the actual error. Use `case` for expected failures.
- Bind an owned file, terminal, or process with `using const`. Keep it alive while a routine borrows it.
- Do not copy a live resource or pass it as `var`. Release resources in their owning scope.

Run `fpas doc patterns` for complete programs with checks.

## Executable not found

1. Build the application with `fpas build --json app.fpasproj`. Check the exit status and `targets[].path`.
2. Locate the test manifest. Each test case starts in that manifest's directory.
3. For `tests/tests.fpasproj` and an executable in the parent directory, use `../app.exe` in `Terminal.Start`.
4. Check the executable name and extension on the active platform. Use an absolute path for a custom child working directory.

The manifest field `root` selects source files. It does not change the test process directory.
For example, `Requested executable: ./app.exe` and a working directory that ends in `/tests` explain a resolved path ending in `/tests/app.exe`.
If the program is beside `tests/`, move up one level in the launch path.
See `fpas doc terminal-testing` for an example and `fpas doc testing` for assertion failures.

## Expected and actual values differ

Suppose a rename test expects one changed item and sees zero.
Run only that test with `fpas test --filter Rename tests/tests.fpasproj`. Read the failure line.

1. Check the fixture. Verify that the selected ID exists and the original label differs from the requested label.
2. Check the intermediate result. Did validation accept the label? Did the update return a record with the new label?
3. Check the rule. If trimming produces the old label and the rule counts only changes, zero is correct. Fix the fixture or expectation.
4. If the returned label is wrong for a valid change, check the update. If only the displayed label is wrong, check which model the view received.

Put each check on its own line. Keep the expected value first in `Assert.Equal`.
See `fpas doc patterns --section "Validation and updates"` for a runnable example.
