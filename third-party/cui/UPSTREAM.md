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
| [App loop](upstream/src/platform/cui_app.c) | `8049fc244f8d671eb27ca4d3c7a7a2aaae5b242c08f7cfc25cb2e92b7f193631` |
| [Wayland](upstream/src/platform/cui_app_wayland.c) | `c23f6ddbeabd376de5c8ab3ed13608916ff75a4d50abc53801e57cc6b118a0a8` |
| [Wayland keymap cache](upstream/src/platform/cui_wayland_keymap.h) | `e3e7f9de3564859ea94ac9010ab09e490337e295d7fa54da4c26e0c5c00a516f` |
| [Dialogs](upstream/src/platform/cui_dialogs.c) | `fce628ff67383463450893a46b7ca25c19947c1c8fdd79e10a09bb6ef2182482` |
| [Window interface](upstream/src/platform/cui_platform.h) | `bbaa4453dc9ae8ab110602c6c5b4803b510a4aac996b58063a77282672f73aa5` |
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
