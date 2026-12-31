# CUI upstream snapshot

The amalgamated [`cui.c`](upstream/cui.c) and [`cui.h`](upstream/cui.h) come
from CUI 1.6.0 on the fork branch `master`.
Generate both files with `python3 tools/amalgamate.py` from
[`f6e58e61ab16ee3f4a51ab1eb6266c65f8a78d25`](https://github.com/tobiasbick/CUI/commit/f6e58e61ab16ee3f4a51ab1eb6266c65f8a78d25).
Keep LF line endings. The fork matches [upstream](https://github.com/yappologistic/CUI/commit/f6e58e61ab16ee3f4a51ab1eb6266c65f8a78d25) at this revision.
See the [native window loop](../../docs/pascal/std/ui/gui/host.md#native-window-loop) and
[picker and hover card regression results](../../docs/future/gui-behavior-tests.md#phase-2--isolated-regression-tests-implemented).

| File | SHA-256 |
| --- | --- |
| `cui.c` | `56ee109fd6df87bde7d548612295d4f1cc36fb0e36ca648062f29f67ba291254` |
| `cui.h` | `3bca79fead7bb394f9599e12c7784ac8210042c819011a46d2d8d3a95addebb0` |

## Core-only build

The [CUI build](../../docs/pascal/program-structure/build/cui-build.md) keeps `upstream/cui.c` and `upstream/cui.h` unmodified.
At build time, [core.fpas](../../src/fpas/compiler/compiler/cli/commands/sdk/cui/core.fpas) writes `cui_core.c` without `cui_render_gl.c`.
[native.fpas](../../src/fpas/compiler/compiler/cli/commands/sdk/native.fpas) defines `CUI_NO_APP` to omit the CUI window and app layer.
Desktop windows use `Std.Ui.Window`, FPAS Vulkan, and the CUI software rasterizer.

## Native integration

Build the SDK library and the bindings from the same snapshot. The version string alone does not identify the ABI.
On Windows and Linux x86-64, the tab options occupy 40 bytes and each graph edge occupies 32 bytes.
Trace options occupy 88 bytes. The trace and flame graph functions return 32 and 24 bytes respectively.
The native bindings use the default tab size, edge style and trace gutter width.
The C inspection adapter reads draw data through the matching header.
Use the matching field, sort, month, input event, window frame and platform records.
The SDK adapter sets theme spacing through the C header. FPAS does not copy the theme record.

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

## Browser module

The [web shim](web/shim/libc.c) and its [headers](web/shim/include/) come from `web/shim` at the same revision.
The [verification build](../../src/fpas/compiler/compiler/cli/commands/sdk/cui/web.fpas) compiles the core through the [widget bridge](../../src/web/widgets.c).
It links the result with the shim and the [FPAS adapter](../../src/web/bridge.c).
The build redirects two definitions in the temporary core for accessible activation and browser file lists.
The source snapshot stays unchanged.
Clang and wasm-ld 21.1.8 produce [cui-wasm32.wasm](web/cui-wasm32.wasm) with SHA-256 `4bccf2229fd6faf09abaf3b0362d30eb515374cec0397869de9ff76342443d70`.
The [WebGL2 shaders](../../src/web/shaders.mjs) implement the modes of the same CUI snapshot.
Distribute the CUI license and component notices with the [browser host](../../docs/pascal/program-structure/compiler/web.md).
