# CUI upstream snapshot

The amalgamated [`cui.c`](upstream/cui.c) and [`cui.h`](upstream/cui.h) come
from CUI 1.5.0 on the fork branch `master`.
Generate both files with `python3 tools/amalgamate.py` from
[`480abe6e696eca97b5f652d517711a7a0cef3123`](https://github.com/tobiasbick/CUI/commit/480abe6e696eca97b5f652d517711a7a0cef3123).
Keep LF line endings. The fork matches [upstream](https://github.com/yappologistic/CUI/commit/480abe6e696eca97b5f652d517711a7a0cef3123) at this revision.
See the [native window loop](../../docs/pascal/std/ui/gui/host.md#native-window-loop) and
[picker and hover card regression results](../../docs/future/gui-behavior-tests.md#phase-2--isolated-regression-tests-implemented).

| File | SHA-256 |
| --- | --- |
| `cui.c` | `bc79cc83b62adec5195c47fce0978298c531b828f88c6612afd81772069b4de7` |
| `cui.h` | `3f7b04471b83473bc6c6625e76fa006ce7ff08bc0ca94bb28c98880916f09a1e` |

## Core-only build

The [CUI build](../../docs/pascal/program-structure/build/cui-build.md) keeps `upstream/cui.c` and `upstream/cui.h` unmodified.
At build time, [cmake/cui-core.cmake](../../cmake/cui-core.cmake) writes `cui_core.c` without `cui_render_gl.c`.
[cmake/cui.cmake](../../cmake/cui.cmake) defines `CUI_NO_APP` to omit the CUI window and app layer.
Desktop windows use `Std.Ui.Window`, FPAS Vulkan, and the CUI software rasterizer.

## Native integration

Build the SDK library and the bindings from the same snapshot. The version string alone does not identify the ABI.
On Windows and Linux x86-64, the tab options occupy 40 bytes and each graph edge occupies 32 bytes.
Trace options occupy 88 bytes. The trace and flame graph functions return 32 and 24 bytes respectively.
The native bindings use the default tab size, edge style and trace gutter width.
The C inspection adapter reads draw data through the matching header.

The unmodified CUI Debug suite passed 43 of 43 tests on Windows and 36 of 36 on Linux with Xvfb.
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
