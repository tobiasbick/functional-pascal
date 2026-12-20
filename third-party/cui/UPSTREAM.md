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

## Optional backends and renderers

Copy the following files from the same revision into `upstream/`.
Preserve the paths and LF line endings.
The [CUI build](../../docs/pascal/program-structure/cui-build.md) uses the combined public header for all translation units.
SDL2, SDL3 and GLFW use the implementations in `cui.c`.
For Wayland, `CUI_NO_APP` omits the combined window layer.
The build uses the separate app loop, dialogs and Wayland source instead.

| File | SHA-256 |
| --- | --- |
| [Internal declarations](upstream/src/cui_internal.h) | `c6b86d8dabfe8be55412b4479ab7cd33b1c1be513ba270eb42b62ba111011698` |
| [App loop](upstream/src/platform/cui_app.c) | `c7fffdfd0666624875f528906b97bf16f07df8ffd2bbf9c49f51ec4a6ac5ecba` |
| [Wayland](upstream/src/platform/cui_app_wayland.c) | `179c12b516147083fe5ad97457efd5f52f2596740fb50002e37ed2f22558b46b` |
| [Dialogs](upstream/src/platform/cui_dialogs.c) | `fce628ff67383463450893a46b7ca25c19947c1c8fdd79e10a09bb6ef2182482` |
| [Window interface](upstream/src/platform/cui_platform.h) | `4a58c47c527d411cba8505058229ea2fe45dbcd560268710323251b4ed6a0d07` |
| [Wake pipe](upstream/src/platform/cui_wake_pipe.h) | `0e93ac514fd02f486264b5c9089d6a1769952b889d9f472bceb0a3541578415e` |
| [Direct3D 12](upstream/src/render/cui_render_d3d12.c) | `5fe40f4436fb08c45db3856ebb15f40e684b319e6a15e4f1c5cc73f5aa39d81a` |
| [Vulkan](upstream/src/render/cui_render_vulkan.c) | `b50b11d87a0d49e476dd397c2ecaa3baf783b8b378a3b4cc707b920606393043` |
| [Fragment shader](upstream/src/render/cui_render_vulkan.frag) | `09d77758f639afb94793331f6cd66f4406e0fe4f26926c61eb445781e90564e9` |
| [Vertex shader](upstream/src/render/cui_render_vulkan.vert) | `3afc8a6240892e52c87c8258bd4277a0cac93df58d74d7408086e90d5adf0463` |
| [Compiled shaders](upstream/src/render/generated/cui_render_vulkan_spirv.h) | `a147f1468cc3b8713bdd98720466e7a4ef2e339270f284baa50446c2b0675b2d` |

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
