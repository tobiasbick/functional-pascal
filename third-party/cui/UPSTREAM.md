# CUI upstream snapshot

The amalgamated [`cui.c`](upstream/cui.c) and [`cui.h`](upstream/cui.h) come
from CUI 1.5.0 on the fork branch `master`.
Generate both files with `python3 tools/amalgamate.py` from
[`ecebbd1b20796a94dc4af1e2500dfabad5bb6e3f`](https://github.com/tobiasbick/CUI/commit/ecebbd1b20796a94dc4af1e2500dfabad5bb6e3f).
Keep LF line endings. The fork matches [upstream](https://github.com/yappologistic/CUI/commit/ecebbd1b20796a94dc4af1e2500dfabad5bb6e3f) at this revision.
See the [native window loop](../../docs/pascal/std/ui/gui/host.md#native-window-loop) and
[picker and hover card regression results](../../docs/future/gui-behavior-tests.md#phase-2--isolated-regression-tests-implemented).

| File | SHA-256 |
| --- | --- |
| `cui.c` | `431cbf7a759f025ac747c9aaa751b6658f3400711366d236951443c18c0caf80` |
| `cui.h` | `72094625260bff1fa318cab13bdc5fcf4c8c81e3dd330f4e1ee35d347e34019e` |

## Native integration

Build the SDK library and the bindings from the same snapshot. The version string alone does not identify the ABI.
On Windows and Linux x86-64, the tab options occupy 40 bytes and each graph edge occupies 32 bytes.
Trace options occupy 88 bytes. The trace and flame graph functions return 32 and 24 bytes respectively.
The native bindings use the default tab size, edge style and trace gutter width.
The C inspection adapter reads draw data through the matching header.

The unmodified CUI Debug suite passed 41 of 41 tests on Windows and 33 of 33 on Linux with Xvfb.
The [separate menu probe](../../docs/future/cui-upstream-bugs.md#cui-186) is outside that suite.

## License notices

| Component | Notice |
| --- | --- |
| CUI | [MIT](LICENSE-CUI.txt) |
| stb_image 2.30, stb_truetype 1.26 and stb_image_write 1.16 | [MIT or public domain](LICENSE-stb.txt) |
| Unicode data | [Unicode License V3](LICENSE-Unicode.txt) |
| Inter Regular and Medium | [SIL Open Font License 1.1](LICENSE-Inter.txt) |
| Geist Medium and Geist Mono | [SIL Open Font License 1.1](LICENSE-Geist.txt) |
| Lucide and Feather icons | [ISC and MIT](LICENSE-Lucide.txt) |

The stb notice reproduces the dual-license text in the amalgamated source.
