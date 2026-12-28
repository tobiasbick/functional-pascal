# Std.Text.Strings

`Std.Text.Strings` searches, splits, joins, and transforms immutable UTF-8
text. Positions count zero-based [Unicode scalars](../../language/types/strings.md).
Matches are exact and case-sensitive. Canonically equivalent spellings can
contain different scalars.

Use [Std.Text.Unicode](unicode.md) for normalization, full case folding,
and grapheme boundaries. Use [Std.Text.Regex](regex.md) for pattern matching.

## Search and split

| Routine | Result |
| --- | --- |
| `StartsWith(Text, Prefix)`, `EndsWith(Text, Suffix)` | Whether the prefix or suffix matches. An empty prefix or suffix always matches. |
| `IndexOf(Text, Needle)` | The first matching scalar index as `Some`, or `None`. An empty needle matches at index zero. |
| `Slice(Text, Start, Count)` | `Count` scalars beginning at `Start`. The start and count must describe a range within the text. |
| `SplitOnce(Text, Separator)` | `Some` with `Before` and `After` the first separator, or `None`. An empty separator matches at the start. |
| `Split(Text, Separator)` | Fields between nonoverlapping separators, in order. Leading, adjacent, and trailing separators produce empty fields. |
| `Join(Items, Separator)` | Items in order with the separator between adjacent items. An empty array yields empty text. |
| `Replace(Text, Needle, Replacement)` | Text with each nonoverlapping match replaced, from left to right. |

`StartsWith` and `EndsWith` compare scalars directly without copying the input to a byte array.
Searches for one ASCII character skip the prefix table and return a Unicode scalar position.

If `Split` receives an empty separator, it returns one string per scalar.
If `Replace` receives an empty needle, it inserts the replacement at every
scalar boundary, including the start and end. Empty text has one boundary.
For repeated matches, `Replace` reuses the UTF-8 bytes of the replacement and decodes the completed output once.

## Trim and transform

| Routine | Result |
| --- | --- |
| `Trim(Text)`, `TrimStart(Text)`, `TrimEnd(Text)` | Text with whitespace removed from both ends, the start, or the end. |
| `TrimCharacters(Text, Characters)` | Text with all matching scalars removed from both ends. `Characters` supplies the set to remove. |
| `LowerAscii(Text)` | Text with ASCII letters `A` through `Z` converted to lowercase. |
| `UpperAscii(Text)` | Text with ASCII letters `a` through `z` converted to uppercase. |
| `Map(Text, Transform)` | Concatenated results of applying `Transform` to each scalar in order. A transformation can emit any string. |
| `Filter(Text, Match)` | The scalars accepted by `Match`, in input order. |
| `Fold(Text, Initial, Combine)` | The result of applying `Combine(State, Scalar)` from left to right. Empty text yields `Initial`. |

The default trim operations use the Unicode 17.0
[`White_Space` property](https://www.unicode.org/Public/17.0.0/ucd/PropList.txt).
Callbacks receive each scalar as a one-scalar string.
`Map`, `Filter` and `Fold` traverse the original string in scalar order.

Use `UpperAscii` for ASCII labels. It preserves letters such as `ü` and `ß`.

```pascal run
program LabelExample;

uses Std.Console as Console;
uses Std.Text.Strings as Strings;

begin
  Console.WriteLn(Strings.UpperAscii('Grüße'));
end;

end program;

```

```text stdout
GRüßE
```

## Verification

The [string operation tests](../../../../tests/native/text/stringoperations.fpas)
and [unit tests](../../../../tests/fpas/std/text/strings.fpas)
check Unicode scalar indices, empty fields, overlapping candidates,
replacement, trimming, ASCII case conversion, and embedded zero bytes.

## Source

| File | Responsibility |
| --- | --- |
| [strings.fpas](../../../../src/fpas/std/text/strings.fpas) | Public string operations |
| [strings/scan.fpas](../../../../src/fpas/std/text/strings/scan.fpas) | UTF-8 traversal and search |
