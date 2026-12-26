# Load a TrueType face

Phase 1 of the [TrueType plan](README.md) adds three entry points to `Std.Graphics.TrueType`.
Each returns `result of (Font, FontError)` and accepts the same optional [limits](parser.md#resource-limits).

| Call | Contract |
| --- | --- |
| `LoadBytes(Data)` | Parse an array of bytes without file access. Retain immutable data for later glyph reads. |
| `LoadFile(Path)` | Open the specified regular file, bound the read and pass the bytes to `LoadBytes`. |
| `LoadSystem(Family)` | Search for a regular face by family. Load the selected file and verify its family again. |

Use [bounded file reads](../../pascal/std/io/fs/file.md) and close each handle on every exit.
Check the byte limit during reads even if the size was available before opening the file.
Keep file access outside the parser and the render loop.

## Search roots

Visit the following directories in order. Resolve platform paths at run time.

| Target | User directories | System directories |
| --- | --- | --- |
| Windows | `%LOCALAPPDATA%\Microsoft\Windows\Fonts` | [Windows Fonts folder](https://learn.microsoft.com/en-us/windows/win32/shell/knownfolderid) (`%WINDIR%\Fonts`) |
| Linux | `$XDG_DATA_HOME/fonts`, then `$HOME/.fonts` | Append `/fonts` to each entry of `$XDG_DATA_DIRS` in order. |

Apply the [XDG defaults](https://specifications.freedesktop.org/basedir/latest/) for unset or empty values.
Use `$HOME/.local/share` for user data and `/usr/local/share:/usr/share` for system data.
Ignore relative paths, duplicate roots and roots with missing base directories.
Never fall back to the working directory.

Walk subdirectories in ordinal name order and inspect regular files with a case-insensitive `.ttf` suffix.
Skip symbolic links and Windows reparse points during discovery.
Bound directory depth, entries visited, candidate count and cumulative metadata bytes.
Stop with a limit error if the search exceeds a budget.

This search covers conventional directories only.
It does not resolve registry-only locations, custom Fontconfig rules, aliases or remote fonts.
Use `LoadFile` for a known path outside the search roots.

## Face selection

1. Reject empty requests. Treat family names only as text.
2. Read the bounded SFNT directory and [OpenType name records](https://learn.microsoft.com/en-us/typography/opentype/spec/name) before loading outlines.
3. Validate string ranges and decode supported Unicode and Windows Unicode records as UTF-16BE.
4. Pair family and subfamily records by platform, encoding and language. Prefer IDs 16 and 17, with IDs 1 and 2 as fallbacks.
5. Compare complete family names after trimming, NFC normalization and Unicode case folding. Accept localized names.
6. Select regular upright faces using `OS/2` weight, width and style when available. Require weight 400 and normal width.
7. Without these metrics, accept the subfamily `Regular` or `Normal`. Never synthesize a style.
8. Take the first valid match in traversal order. Recheck the metadata in the loaded bytes before returning.

Skip unreadable, malformed and unsupported candidates while other candidates remain.
If no face succeeds, return the first error from a matching face.
Otherwise report an incomplete search if an I/O failure prevented inspection.
Return `FamilyNotFound` only after a complete search without a match.
Explicit file and byte loads report their own errors directly.
Only the [application](game-ui.md) chooses another family or the bitmap fallback.

## Verification

- Inject temporary search roots and generated test data. Exercise both root policies without modifying any installed fonts.
- Cover non-ASCII paths, nested directories, renamed files, duplicate families, localized names, bold-only families and missing roots.
- Test invalid UTF-16, files that change during loading, unreadable entries, link loops and exhausted budgets.
- On Windows and Linux, compare all three entry points on the same installed face when available.
- Compare glyph IDs, advances and outlines. Skip only the installed-face check when no suitable face exists.
- Run the remaining tests with empty search roots. Never download or copy a system font into the repository.
