# Std.Globalization

Use `Resolve` to select an immutable `Locale` for display. Pass it to each operation.
Different tasks can use different locales at the same time.
Use [Std.Text.Format](text/format.md) and [Std.Text.Parse](text/parse.md) for protocols and configuration files.

```pascal run
program LocalDisplay;

uses Std.Console as Console;
uses Std.Globalization as G;
uses Std.Text.Parse as Parse;

begin
  const German: G.Locale := G.Resolve('de-DE', G.Fallback.Exact).Unwrap();
  const English: G.Locale := G.Resolve('en-US', G.Fallback.Exact).Unwrap();
  const Amount: decimal := Parse.Decimal('1234.565').Unwrap();
  Console.WriteLn(G.FormatDecimal(German, Amount, 2));
  Console.WriteLn(G.FormatDecimal(English, Amount, 2));
end program;

```

```text stdout
1.234,56
1,234.56
```

## Select a locale

`Resolve(Requested, Policy)` checks the tag before it searches for data.
Use two or three ASCII letters for the language. Separate subtags with hyphens.
An optional four-letter script precedes an optional two-letter or three-digit region.
Each subsequent variant has five to eight ASCII letters or digits, or four characters starting with a digit.
The limit is 85 characters. Duplicate variants, extensions and private use tags return `LocaleError.InvalidTag`.
Validation checks the structure. It does not check registry assignments.

| `Fallback` | Search for `de-Latn-AT` |
| --- | --- |
| `Exact` | Only `de-Latn-AT` |
| `Parents` | `de-Latn-AT`, `de-Latn`, `de` |
| `Root` | The same chain, then `und` if no data matches |

Each parent drops one trailing subtag. No search can revisit a tag.
If the search fails, `MissingData` contains the canonical request.
`Tag(Place)` returns the selected tag. For example, `de-at` with `Parents` selects `de`.
A language and its default region share data. Each has its own exact tag.

| Installed tags | Example number | Example date and time | Currency code |
| --- | --- | --- | --- |
| `de`, `de-DE` | `12.345,67` | `02.01.2026, 13:04:05` | After |
| `en`, `en-US` | `12,345.67` | `Jan 2, 2026, 1:04:05 PM` | Before |
| `tr`, `tr-TR` | `12.345,67` | `2 Oca 2026 13:04:05` | Before |
| `pl`, `pl-PL` | `12 345,67` | `2 sty 2026, 13:04:05` | After |
| `und` (invariant root) | `12345.67` | `2026-01-02 13:04:05` | Before |

## Host discovery

Import `Std.Globalization.Host` and call `Discover()` to request an optional tag.
Windows supplies the user locale through [GetUserDefaultLocaleName](https://learn.microsoft.com/en-us/windows/win32/api/winnls/nf-winnls-getuserdefaultlocalename).
On Linux the first nonempty value of `LC_ALL`, `LC_MESSAGES` or `LANG` wins.
The reader removes the codeset suffix and converts underscores to hyphens. `C` and `POSIX` select `und`.
An unavailable or unsupported tag gives `None`. Pass a returned tag to `Resolve` with your own fallback policy.
No operation changes the process locale.

## Numbers and plural forms

Use `FormatDecimal(Place, Value, Places)` for decimal values and `FormatFloat` for finite `float64` values.
Both round the original value to `Places` fractional digits with ties to even.
For example, decimal `2.675` rounds to `2.68`. The nearest `float64` rounds to `2.67`.
Grouping follows rounding. Each group after the first has three digits.
Polish grouping starts at five integer digits. The root omits grouping.

`FormatCurrency(Place, Value, Code, Places)` takes a decimal and an explicit precision.
Use three uppercase ASCII letters. Other spellings return `InvalidCurrency`.
The routine checks the shape only. It inserts U+00A0 between the code and amount.
The minus sign precedes both. A negative zero keeps its sign.

Use [Std.Globalization.Messages](globalization/messages.md) to select a translation and insert named arguments.
`Plural(Place, Count)` returns a `Cardinal` for a `uint64` count.
Polish uses `One` for 1 and `Few` for endings 2 to 4 except 12 to 14. Other Polish integers use `Many`.
German, English and Turkish use `One` for 1 and `Other` otherwise. The root always uses `Other`.

## Dates and times

Pass a [Calendar](time/calendar.md) date to `FormatDate` and a time of day to `FormatTime`.
The clock omits fractions. US English uses U+202F before AM or PM.
`FormatInstant(Place, Moment, Zone)` converts the instant with [Zones.At](time/zones.md) and preserves any `ZoneError`.
Choose the zone independently of the language. Use `OpenFrom` for a TZif directory or `FromTzif` for bytes.
Two instants in a daylight saving overlap can produce the same display text. Store the instant separately.

## Comparison and casing

Import `Std.Globalization.Collation` when you need the Unicode tables for comparison or case conversion.
`Lower(Place, Input)` and `Upper(Place, Input)` use Unicode casing.
Turkish distinguishes `I` and `ı` from `İ` and `i`. Lowercasing also recognizes a separate combining dot above.

`Compare(Place, Left, Right)` returns −1, 0 or 1. It ignores case and respects canonical equivalence.
The ordering covers a Latin subset. It does not implement the full Unicode Collation Algorithm.

1. Apply Turkish casing when applicable. Fold case and decompose to [Unicode NFD](text/unicode.md).
2. Compare base scalars in code point order. `LetterOrder(Place)` selects the special letters.
   Turkish orders `ç ğ ö ş ü` after their base letters and `ı` before `i`.
   Polish orders `ą ć ę ł ń ó ś` after their base letters and `z` before `ź` before `ż`.
3. Compare remaining combining marks by position and scalar value. For example, German orders `a` before `ä` before `b`.

Use `MakeKey(Place, Input)` for repeated comparisons. Store `LocaleTag`, `Version` and `Weights` together.
The version includes `DataVersion`, the Unicode version and the ordering revision.
`CompareKeys(Left, Right)` returns `IncompatibleKeys` for different tags or stale versions.
Keep the original strings to rebuild keys. Locale comparison leaves identifier lookup and dictionary equality unchanged.

## Rebuild the catalogue

The [generator](../../../tools/globalization/generate.fpas) reads [CLDR JSON 48.0.0](https://github.com/unicode-org/cldr-json/tree/48.0.0/cldr-json).
The [generated profiles](../../../src/fpas/std/globalization/catalog.fpas) use the [Unicode License v3](../../../third-party/cui/LICENSE-Unicode.txt).
Ordinary builds need no network access.

1. Copy `cldr-core/supplemental/plurals.json` to `.temp-data/p42-cldr/plurals.json`.
2. For each `L` in `de`, `en`, `tr` and `pl`, copy these files into that directory.
   - Save `cldr-numbers-full/main/L/numbers.json` as `L-numbers.json`.
   - Save `cldr-dates-full/main/L/ca-gregorian.json` as `L-ca-gregorian.json`.
3. Run these commands from the repository root. On Windows add `.exe` to the executable names.

```sh
bin/fpas build --release tools/globalization/generate.fpas .temp-data/p42-gen
.temp-data/p42-gen .temp-data/p42-cldr .temp-data/p42-catalog.fpas
bin/fpas fmt .temp-data/p42-catalog.fpas
```

4. Compare the output with `catalog.fpas` before replacing it. The generator rejects unknown patterns and checks integer plural rules.
5. For a new release, update the version check, generated version and data links together.
   Review the [Polish](https://github.com/unicode-org/cldr/blob/release-48/common/collation/pl.xml) and [Turkish](https://github.com/unicode-org/cldr/blob/release-48/common/collation/tr.xml) ordering rules separately.
   Change the ordering revision when weights change. Run the tests and measure the cost before adding more locales.

## Tests

Run `bin/fpas test tests/fpas/std/globalization-tests.fpasproj` for the [locale tests](../../../tests/fpas/std/globalization/locale.fpas).
Run `bin/fpas test --filter LocalizedClockCrossesBerlinTransitions tests/fpas/std/time-tests.fpasproj` for the [transition test](../../../tests/fpas/std/time/zones.fpas).

[Public API](../../../src/fpas/std/globalization.fpas) ·
[Profile model](../../../src/fpas/std/globalization/model.fpas) ·
[Tag validation](../../../src/fpas/std/globalization/tags.fpas) ·
[Host discovery](../../../src/fpas/std/globalization/host.fpas) ·
[Comparison and casing](../../../src/fpas/std/globalization/collation.fpas)
