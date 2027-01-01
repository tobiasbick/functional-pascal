# Std.Text.Unicode

Use `Std.Text.Unicode` for normalization, default case conversion, character
properties, and extended grapheme boundaries. Import it with
`uses Std.Text.Unicode as Unicode;`. `DataVersion` reports Unicode 17.0.0.

## Normalization and case

| Routine | Result |
| --- | --- |
| `Normalize(Input, Form.NFC)` | Canonical composition |
| `Normalize(Input, Form.NFD)` | Canonical decomposition |
| `Normalize(Input, Form.NFKC)` | Compatibility composition |
| `Normalize(Input, Form.NFKD)` | Compatibility decomposition |
| `Lower(Input)`, `Upper(Input)` | Default Unicode lower- and uppercase forms |
| `CaseFold(Input)` | Full default Unicode case fold |
| `EqualsIgnoreCase(Left, Right)` | Equality after full case folding |

Normalize both operands before a comparison that must treat canonically
equivalent spellings as equal. If you normalize many strings to one form,
call `PrepareNormalizer(Form)` once and pass its result to
`NormalizeWith(Input, Normalizer)`.

Case conversion can change the number of scalars. For example, the
uppercase form of `ß` is `SS`. The conversion uses default Unicode rules,
including Greek final sigma. Locale-specific conversions are outside this API.

## Graphemes and properties

| Routine | Result |
| --- | --- |
| `Graphemes(Input)` | Extended grapheme clusters in input order |
| `GraphemeBoundaries(Input)` | Scalar offsets at grapheme boundaries, including 0 and the end |
| `GraphemeCount(Input)` | Number of extended grapheme clusters |
| `Category(Code)` | Two-letter Unicode General_Category of a code point |
| `IsWhiteSpace(Code)` | Whether the Unicode White_Space property applies |

A cluster can contain a base character with combining marks, an emoji
sequence, or a regional-indicator pair. Grapheme boundaries preserve these
units when slicing text. Use [Std.Ui.Tui](../ui/tui.md#cell-width) for the terminal cell-width policy.
[String indexing](../../language/types/strings.md) uses Unicode scalars.

## Example

```pascal run
program UnicodeDemo;

uses Std.Console as Console;
uses Std.Text.Unicode as Unicode;

begin
  Console.WriteLn(Unicode.Normalize('A' + #778, Unicode.Form.NFC));
  Console.WriteLn(Unicode.CaseFold('Straße'));
end program;

```

```text stdout
Å
strasse
```

## Regenerate the tables

Download the [Unicode 17.0.0 character database](https://www.unicode.org/Public/17.0.0/ucd/).
Keep its subdirectories. The generator reads `UnicodeData.txt`,
`SpecialCasing.txt`, `CaseFolding.txt`, `DerivedNormalizationProps.txt`,
`DerivedCoreProperties.txt`, `PropList.txt`, `auxiliary/GraphemeBreakProperty.txt`,
`Scripts.txt`, `auxiliary/WordBreakProperty.txt`, `EastAsianWidth.txt` and `emoji/emoji-data.txt`.
From the repository root, build and run it
with the extracted database and the existing destination directory.

```sh
bin/fpas build tools/unicode/generate.fpas .temp-data/generate-unicode
.temp-data/generate-unicode .temp-data/ucd src/fpas/std/text/unicode/data
```

The generator stores sorted ranges and mappings as groups of four ASCII digits.
Each group represents one 24-bit value. At initialization, each data unit decodes
its tables into arrays of `uint32`. Each lookup searches these arrays directly.
`GraphemeCount` scans the text without building an array of clusters.

The SDK includes
the [Unicode data license](../../../../third-party/cui/LICENSE-Unicode.txt).

## Verify the tables

Run [the library suite](../../../../tests/fpas/std/text-tests.fpasproj) with
`fpas test`. For the complete Unicode normalization and grapheme cases and
the default full case mappings, use the verification program. Point it at
the same database directory.

```sh
bin/fpas build tools/unicode/verify.fpas .temp-data/verify-unicode
.temp-data/verify-unicode .temp-data/ucd normalization
.temp-data/verify-unicode .temp-data/ucd graphemes
.temp-data/verify-unicode .temp-data/ucd words
.temp-data/verify-unicode .temp-data/ucd scripts
.temp-data/verify-unicode .temp-data/ucd folding
```

The normalization suite checks the relations in `NormalizationTest.txt` for
all four forms. The grapheme suite checks the cluster count, boundaries and text of each cluster
against `auxiliary/GraphemeBreakTest.txt`.
The word suite compares all [Unicode regex boundaries](regex.md#unicode-text-mode) with `auxiliary/WordBreakTest.txt`.
The script suite matches every listed scalar against its long Script name in `Scripts.txt`.
The folding suite checks the common and full mappings in `CaseFolding.txt`.
Each suite must check at least one row. The verifier reports the line number
for missing fields, unknown folding statuses and misplaced grapheme markers.
The [verification tests](../../../../tests/native/text/unicodeverification.fpas)
use small input files and run without the Unicode database.

## Source

| File | Responsibility |
| --- | --- |
| [unicode.fpas](../../../../src/fpas/std/text/unicode.fpas) | Public Unicode API |
| [normalize.fpas](../../../../src/fpas/std/text/unicode/normalize.fpas) | Decomposition, canonical ordering, and composition |
| [graphemes.fpas](../../../../src/fpas/std/text/unicode/graphemes.fpas) | Extended grapheme boundaries |
| [tables.fpas](../../../../src/fpas/std/text/unicode/tables.fpas) | Table decoding, lookup and scalar conversion |
| [casing.fpas](../../../../src/fpas/std/text/unicode/data/casing.fpas) | Generated case mappings |
| [normalization.fpas](../../../../src/fpas/std/text/unicode/data/normalization.fpas) | Generated normalization mappings |
| [cellwidths.fpas](../../../../src/fpas/std/text/unicode/data/cellwidths.fpas) | Generated East Asian Width and emoji presentation ranges |
| [graphemes.fpas](../../../../src/fpas/std/text/unicode/data/graphemes.fpas) | Generated grapheme properties |
| [properties.fpas](../../../../src/fpas/std/text/unicode/data/properties.fpas) | Generated character categories and properties |
| [search.fpas](../../../../src/fpas/std/text/unicode/data/search.fpas) | Generated Script and Word_Break tables |
| [generate.fpas](../../../../tools/unicode/generate.fpas) | Regenerate data from the Unicode database |
| [verify.fpas](../../../../tools/unicode/verify.fpas) | Run the Unicode reference suites |
| [unicode.fpas](../../../../tests/fpas/std/text/unicode.fpas) | SDK behavior tests |
