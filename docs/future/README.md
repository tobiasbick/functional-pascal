# Proposals and open gaps

Use this index for open work and deferred decisions. The [handbook](../pascal/README.md) describes implemented behavior.

| Topic | Scope |
| --- | --- |
| [API clients and real-time media](api-clients/README.md) | Audio, WebRTC, SIP and interoperability tests |
| [Build performance](build-performance.md) | Shorter edit and test cycles, unit reuse, bootstrap time and compiler memory use |
| [CUI upstream bugs](cui-upstream-bugs.md) | Verify symptoms and search existing reports before filing |
| [CUI pull request checklist](cui-checklist.md) | Check regressions and evidence for a proposed upstream fix |
| [Dogfooding gaps](dogfooding-gaps.md) | Gaps found in FPAS applications and tests |
| [GUI behavior tests](gui-behavior-tests.md) | Test the public GUI driver and isolated widget behavior |
| [GUI window migration](gui-window/README.md) | Use Std.Ui.Window for desktop applications and games and remove the CUI app layer from the SDK |
| [NemoChonk-Nano-95B-A7B agent review](nemochonk-nano-95b-a7b.md) | Agent-friendly language, CLI and documentation proposals |
| [Pure functions and referential transparency](pure-functions/README.md) | Check effects, prove when a call can be replaced by its value and verify the guarantees across units and native targets |
| [Qwen4-35B-A3B review](qwen4-35b-a3b.md) | Deferred decisions on extension methods, the terminal escape character and reproducible dependencies |
| [Runtime gaps](runtime-gaps.md) | Native targets, static ELF linking and deferred execution features |
| [Scientific computing](science/README.md) | Quantities, performance, linear algebra, numerics, statistics, physics, signals, chemistry, geography, astronomy and dimensional analysis |
| [TrueType font renderer](truetype/README.md) | Load local fonts on Windows and Linux, build glyph atlases in FPAS and draw game text without shipping a font |
| [Typed low-level units](fpasm/README.md) | Standalone `.fpasm` units for byte and integer SIMD, raw memory access, and atomics without C11 bootstrap codegen |

Use the [documentation index](../README.md) to find implemented language, SDK and tool behavior.
