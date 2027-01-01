# Std.Text.Regex

Use `Std.Text.Regex` for reusable regular expressions over Unicode scalars.
Import it with `uses Std.Text.Regex as Regex;`. `Compile(Source)` checks the
pattern and returns `result of [Pattern, RegexError]`.
`RegexError.Invalid` reports invalid syntax. `RegexError.Limit` reports a size limit.
`RegexError.Replacement` identifies a problem in a replacement template.
Each error carries a zero-based scalar offset and a message.
Use `Quote(Text)` to turn user-supplied literal text into a pattern.

## Pattern syntax

| Pattern | Meaning |
| --- | --- |
| `a`, `ab`, `a|b` | Literal, sequence, and ordered alternatives |
| `.` | One scalar other than line feed |
| `[a-zé]`, `[^a-z]` | Inclusive ranges, literals, and complemented classes |
| `\d`, `\s`, `\w` | ASCII digits, whitespace, and word characters |
| `\D`, `\S`, `\W` | Complements of the ASCII classes |
| `\p{L}`, `\p{Lu}`, `\P{Nd}` | Unicode general categories and their complements |
| `\n`, `\r`, `\t`, `\f`, `\v` | Controls |
| `\xHH`, `\uHHHH`, `\x{HHHHH}` | A hexadecimal Unicode scalar |
| `^`, `$`, `\A`, `\z` | Start and end assertions |
| `\b`, `\B` | ASCII word boundary and its complement |
| `(x)`, `(?:x)`, `(?<name>x)`, `(?P<name>x)` | Capturing, noncapturing, and named groups |
| `*`, `+`, `?`, `{n}`, `{n,}`, `{n,m}` | Quantifiers. Add a trailing `?` for lazy matching. |

Use a backslash before a literal metacharacter, such as `\.`. FPAS
single-quoted strings preserve backslashes. Group names use ASCII letters,
digits, and underscores. A name starts with a letter or underscore.

Use `CompileWith(Source, Options(...))` to set pattern-wide flags.

- `IgnoreCase` uses Unicode simple case folding for character tests.
- `Multiline` also lets `^` and `$` match at line feed boundaries.
- `DotAll` lets dot match a line feed.
- `UnicodeText` enables script names and Unicode word boundaries.

The matcher uses ordered Thompson states. Equal states at the same input
position share work. State visits in one search grow at most with the input length times the compiled program size.
Unsupported syntax includes backreferences, lookaround, and inline flags.
Patterns can contain up to 4096 scalars and 128 nested groups. Each explicit
repetition bound can be at most 1000. The compiled program can have up to
16,384 instructions.

## Unicode text mode

Use `CompileWith(Source, Options(UnicodeText := true))` to select Unicode 17 text rules.
The default keeps ASCII word boundaries and accepts only general categories in property tests.
Both modes use the same ASCII classes for `\w`, `\d` and `\s` and their complements.
`IgnoreCase` still considers simple case equivalents. For example, Kelvin sign folds to ASCII `k`.

Use the exact long [Script](https://www.unicode.org/reports/tr24/) value in a property test.
For example, `\p{Greek}` accepts a Greek scalar and `\P{Greek}` accepts all other scalars.
Use `[\p{Latin}\p{Han}]` to combine scripts. A script test checks the original scalar even with `IgnoreCase`.
The test uses `Scripts.txt`. It does not expand `Script_Extensions`.
Shared punctuation can have `Common`. A combining mark can have `Inherited`.

`\b` uses the [default Unicode word boundaries](https://www.unicode.org/reports/tr29/tr29-47.html#Word_Boundaries).
`\B` matches the remaining scalar offsets.
For example, `\bcan\b` does not match inside `can't`. The boundary test keeps a base and its combining marks together.
It also recognizes boundaries around punctuation. An empty input has no Unicode word boundary.
Use a language-specific segmenter when words require dictionary lookup.

For patterns with a Unicode boundary assertion, the matcher computes one flag per scalar offset in a linear pass.
The Thompson program keeps the same instruction limit. Script tests use a range lookup in one consuming instruction.

## Searching and editing

| Routine | Result |
| --- | --- |
| `IsMatch(Pattern, Input)` | Whether any part of Input matches |
| `Find(Pattern, Input)`, `FindFrom(Pattern, Input, From)` | First match, optionally from a scalar offset |
| `FullMatch(Pattern, Input)` | Captures when the whole input matches |
| `GroupIndex(Pattern, Name)` | Index of a named capture |
| `FindAll(Pattern, Input, Limit)` | Up to Limit nonoverlapping matches |
| `Split(Pattern, Input, Limit)` | Fields before, between, and after up to Limit matches |
| `Replace(Pattern, Input, Template, Limit)` | Text with up to Limit matches substituted |

A match returns `Whole` and `Groups`. Each span has zero-based scalar `Start`
and `Count`. Group zero is the whole match. A nonparticipating capture has
`None`. Earlier alternatives take precedence. Greedy quantifiers prefer more
repetitions, and lazy quantifiers prefer fewer.

`FindAll` advances one scalar after an empty match. An empty match at the end
can occur once. `Split` preserves empty fields and omits the matched
separators. A limit of zero performs no edits and finds no matches.

Use `$0`, `$1`, or `${name}` in a replacement. Braces also work with
numbers. Use `$$` for a literal dollar sign. An unmatched capture substitutes
empty text. An unknown reference returns a replacement error, even if the
pattern would find no match.

## Example

```pascal run
program RegexDemo;

uses Std.Console as Console;
uses Std.Text.Regex as Regex;

begin
  const Pattern: Regex.Pattern := Regex.Compile('(?<word>\p{L}+)-(\d+)').Unwrap();
  Console.WriteLn(Regex.Replace(Pattern, 'Ömega-17', '${word}:$2', 1).Unwrap());
end program;

```

```text stdout
Ömega:17
```

## Source

| File | Responsibility |
| --- | --- |
| [regex.fpas](../../../../src/fpas/std/text/regex.fpas) | Public pattern, searches, and edits |
| [charset.fpas](../../../../src/fpas/std/text/regex/charset.fpas) | Character classes and escapes |
| [parser.fpas](../../../../src/fpas/std/text/regex/parser.fpas) | Pattern grammar and capture names |
| [compiler.fpas](../../../../src/fpas/std/text/regex/compiler.fpas) | Ordered Thompson program |
| [matcher.fpas](../../../../src/fpas/std/text/regex/matcher.fpas) | Matching, captures, and input spans |
| [words.fpas](../../../../src/fpas/std/text/regex/words.fpas) | Unicode word boundary rules |
| [model.fpas](../../../../src/fpas/std/text/regex/model.fpas) | Shared types |
| [replacement.fpas](../../../../src/fpas/std/text/regex/replacement.fpas) | Replacement templates |
| [regex.fpas](../../../../tests/fpas/std/text/regex.fpas) | SDK behavior tests |
