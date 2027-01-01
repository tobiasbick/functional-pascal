---
name: fpas
description: Write, review, format, test and debug Functional Pascal (FPAS) programs, units and libraries. Use for .fpas sources, .fpasproj projects, FPAS .workspace files, Std.* lookups and FPAS diagnostics. Use fpasm for the body of a .fpasm kernel.
---

# Functional Pascal

FPAS is a functional-first Pascal language with selected Ada conventions. Delphi and Free Pascal syntax can produce different results or fail.
Use the project's SDK. Run `fpas env` to check the target and library paths.
On Windows, the executable is `fpas.exe`. A source checkout publishes it under `bin/`.

## Start with the task

- For an existing application, find its manifest, tests and nearest unit. Follow the local names and project boundaries.
- For a new project, preview `fpas init project Demo --dry-run`. Omit `--dry-run` to create it. Run `fpas run Demo/Demo.fpasproj`.
- For unfamiliar syntax, request a section such as `fpas doc language --section "Declarations and calls"`. Get the full reference with `fpas doc language`.
- For an unfamiliar call, inspect the installed declaration before writing it. For example, `fpas doc Std.Console.WriteLn` gives the import, signature and constraints.
- For an error, fix the first relevant diagnostic. Look up its code, for example `fpas doc FP1201`. See `fpas doc common-errors` for corrections.
- For a typed kernel, use the `fpasm` skill or `fpas doc fpasm`. Keep the caller in ordinary FPAS.

## Avoid common mistakes

| Write | Common mistake | Rule |
| --- | --- | --- |
| `uses Std.Console as Console;` | `uses Std.Console;` | Give each unit its own alias. |
| `Console.WriteLn('ok');` | `Console.WriteLine("ok");` | Names are case-sensitive. Quote ordinary strings with single quotes. |
| `const N: int64 := 3;` | `let N = 3;` | Give each binding a type and initializer. |
| `var Items: array of string := [];` | `array<string>` | Use `var` for reassignment and `of` for element types. |
| `dict of string to int64` | `dict<string, int64>` | Use `[:]` for an empty dictionary. |
| `if N = 0 then ... end if;` | `if N == 0 then begin ... end;` | Use `=` and `<>` for comparisons. Close the named construct. |
| `Point(X := 1, Y := 2)` | `Point(1, 2)` | Supply field names for records. |
| `Step(var State);` | `Step(State);` for a writable argument | Mark the borrow in the declaration and call. |
| `discard ReadCount();` | `ReadCount();` for a function | Consume each result. |
| `when Some(const X: int64):` | `when Some(X):` to bind a value | Give each payload binding a type. |
| `@Test.Fact` | `@Test.Fact()` | Omit parentheses for annotations without arguments. |

## Run one file

Save this program as `main.fpas` in an empty directory.
It passes a named function to `Find` and handles both possible results.

```pascal run
program FirstEven;

uses Std.Collections.Arrays as Arrays;
uses Std.Console as Console;

function IsEven(Value: int64): boolean;
begin
  return Value mod 2 = 0;
end function;

begin
  const Values: array of int64 := [3, 8, 4];
  case Arrays.Find(Values, IsEven) of
    when Some(const Found: int64):
      Console.WriteLn($'first={Found}');
    when None:
      Console.WriteLn('no match');
  end case;
end program;

```

```sh
fpas check main.fpas
fpas run main.fpas
```

```text stdout
first=8
```

To keep a native executable, run `fpas build main.fpas ./app` and `./app` on Linux or WSL.
On Windows, run `fpas build main.fpas app.exe` and `.\app.exe`.

## Values and control flow

- Write `//` comments. Use `'it''s'` for an embedded quote and `$'total={Total:F2}'` for interpolation. Double literal braces inside interpolated strings.
  Join text and character codes explicitly, as in `'line' + #10`.
- Close the main block with `end program;`. Close a `repeat` loop with `end repeat until Done;`.
- Bind values after `begin`. Keep local names distinct from visible types, aliases, routines and other bindings.
- Integer literals default to `int64` and fractions to `float64`. Match operand types. Use `cast N as uint64` only after checking the range.
- Use `div` and `mod` for integers. Use `/` for floats and decimals. Overflow raises a runtime diagnostic. See `fpas doc Std.Math.Integer` for checked and wrapping operations.
- Boolean `and` and `or` short-circuit. Parenthesize combinations such as `(A and B) or C`.
- Use `if Ready then ... elsif Waiting then ... else ... end if;`. An `if` expression requires `else`. Write `null;` for an empty statement body.
- Write `for Item: T in Items do ... end for;` or `for I: int64 := 0 to Items.Length() - 1 do ... end for;`.
  Both counted bounds are inclusive. An ascending loop skips an empty range.
- Arrays and strings start at index zero. `Items[2..5]` includes both endpoints. A stored slice is an independent copy.
  `Text.Length()` counts Unicode scalars. `Text.ToUtf8Bytes().Length()` counts bytes.
- `Key in Table` tests dictionary membership. Iteration visits keys in insertion order. Use `array.Generate(Count, ItemAt)` to compute elements from their indices.

## Functions and data

Prefer a function from inputs to a new value when the caller can own the update.
Keep I/O near the application boundary. Pass behavior as a named routine or a closure.

- Use `function Add(A: int64; B: int64): int64;` with `return A + B;` and `end function;`.
  Use `procedure Reset();` with `end procedure;` for actions. Call with `Add(1, B := 2)` or `Reset()`.
- Pass arguments in declaration order. After the first named argument, name each remaining argument.
  Prefer labels for several similar values. A value parameter is read-only. A `var` argument needs a writable location.
  Keep writable borrows disjoint. Compute a length before passing its array by `var` if a later argument needs it.
- A callback type looks like `function(Item: int64): boolean`. Pass `IsEven` as a value and `IsEven(N)` to invoke it.
  Closures capture immutable values. Mark a callback parameter `escaping` if the routine stores or returns it.
- Put `requires Count >= 0;` and `ensures (Size: int64): Size >= 0;` after the routine heading, before `begin`.
  State actual caller obligations and successful results. Omit tautologies. Keep contracts free of I/O, `try` and writable arguments.
- Declare `type Point = record X: int64; Y: int64; end record;`. Make a modified copy with `P with (X := 10)`.
  Mark fields and methods `public` for use outside the unit.
- Declare `type Shape = enum Empty; Circle(Radius: int64); end enum;`. Use `Shape.Circle(3)` and `when Shape.Circle(const R: int64):`.
- Write `Box of [int64]` for one type argument and `Pair of [string, int64]` for two.
  A generic function can declare `of [T]` after its name and `where T: Printable;` after its heading.

## Absence, errors and ownership

- For absence, use `option of [T]` with `Some(Value)` or `None`. For a recoverable failure, use `result of [T, E]` with `Ok(Value)` or `Error(Cause)`.
- In a compatible function, `try Expr` extracts the success value or returns the failure immediately.
  Use `case` to recover locally. Reserve `.Unwrap()` for an established success condition or a test.
- Cover every variant of an enum, error, option, result, boolean or subrange with unguarded arms. Omit `else` for these types.
  Integer, character and string cases require `else`. Use `is Some(_)` for a nonbinding test.
- Bind an owned resource with `using const Handle: T := Acquire();`. The scope releases resources in reverse order.
  Borrow the handle synchronously. Do not copy it, let a closure retain it or return the binding.

## Look up the library

Use `fpas doc --search Button --scope Std.Ui.Gui` for a partial name.
Use `fpas doc --search "working directory" --scope guides` to find examples.
Read only the topics you need from `fpas doc --topics`.

| Task | Call or guide |
| --- | --- |
| Transform or select values | `Arrays.Map(Items, Transform)`, `Arrays.Filter(Items, Match)`, `Arrays.Find(Items, Match)` from `fpas doc Std.Collections.Arrays` |
| Split text | `Strings.Split(Text, Separator)` keeps empty fields. See `fpas doc Std.Text.Strings.Split`. |
| Parse a decimal integer | `Parse.Int64(Text, Format.Radix.Decimal)` returns a result. See `fpas doc Std.Text.Parse.Int64` and `fpas doc Std.Text.Format.Radix`. |
| Read arguments | `Process.Arguments()` returns an array of strings. See `fpas doc Std.Process.Arguments`. |
| Read UTF-8 or parse JSON | `File.ReadText(Path)` and `Json.Parse(Text.ToUtf8Bytes())` return results. See `fpas doc Std.Io.Fs.File.ReadText` and `fpas doc Std.Text.Json.Parse`. |
| Compose validation, I/O or tasks | `fpas doc patterns` |
| Build an interactive application | Use `Std.Ui.Mvu` for the model, update and view. Read `fpas doc mvu`, then `fpas doc gui` or `fpas doc tui`. |
| Test interaction | `fpas doc gui-testing` for desktop controls or `fpas doc terminal-testing` for a terminal process |

## Projects and tests

Put `unit App.Math;` in `app/math.fpas` under the project root. Close with `end unit;`.
Export unit declarations with `public`. Import the unit with `uses App.Math as Math;`.
A program has no public declarations. The SDK owns `Std`.

Use `fpas doc projects --json` for manifest schemas. A `.fpasproj` uses version 1 and a case-sensitive name.
A `program` has an `entry`. A `units` library declares `namespaces` and `exports`.
Add the library path to the consumer's `references`. Listing projects together in a `.workspace` does not grant imports.
Resolve manifest paths relative to their own manifest.

For annotated tests, start with `fpas init tests Checks` or follow the existing `tests` project.
Use `namespaces` for test units. Import `Std.Test` as `Test` and `Std.Test.Assert` as `Assert`.
Put `@Test.Fact` above a parameterless procedure. Call `Assert.Equal(Expected, Actual);`.
See `fpas doc testing` for the complete file layout and test selection.

## Verify the change

1. During development, check the affected file or project and run focused tests. For example, use `fpas test --filter Search Checks/Checks.fpasproj` for matching tests.
2. Format changed sources with `fpas fmt main.fpas`. Verify with `fpas fmt --check main.fpas`.
3. Check the owning project or workspace. For example, use `fpas check --json fpas.workspace` for structured diagnostics.
4. Run the relevant test project and exercise the executable when its behavior changed. Measure performance with `--release`.
5. For a rejected CLI invocation, read `fpas COMMAND --help` for that command or `fpas schema --json` for the full catalog.
