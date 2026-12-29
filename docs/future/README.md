# Proposals and open gaps

Use this index for open work and deferred decisions. The [handbook](../pascal/README.md) describes implemented behavior.

| Topic | Scope |
| --- | --- |
| [API clients and real-time media](api-clients/README.md) | Audio, WebRTC, SIP and interoperability tests |
| [Bootstrap performance and code size](bootstrap-performance.md) | Stage 1 array copies, runtime generation and C bootstrap size |
| [Build performance](build-performance.md) | Shorter edit and test cycles, unit reuse, bootstrap time and compiler memory use |
| [CUI upstream bugs](cui-upstream-bugs.md) | Verify symptoms and search existing reports before filing |
| [CUI pull request checklist](cui-checklist.md) | Check regressions and evidence for a proposed upstream fix |
| [Dogfooding gaps](dogfooding-gaps.md) | Gaps found in FPAS applications and tests |
| [Agent-friendly tooling review](agent-reviews.md) | Deferred language, CLI, documentation, standard library and dependency proposals |
| [GUI behavior tests](gui-behavior-tests.md) | Test the public GUI driver and isolated widget behavior |
| [Language and compiler gaps](language-gaps.md) | Owned-resource error mapping, reserved enum variant names and scalar `result` allocations |
| [Pure functions and referential transparency](pure-functions/README.md) | Evaluate conditional purity for collection callbacks and further substitutions under the [value rules](../pascal/language/functions/pure.md) |
| [Runtime gaps](runtime-gaps.md) | Native targets, static ELF linking, deferred execution features and unchecked FPASM pointers |
| [Standard library](std/README.md) | Eight phases for binary data, diagnostics, formats, compression, exact arithmetic, system services, testing and databases |
| [TrueType gaps](truetype-gaps.md) | Reconsider multi-channel signed distance fields only if an application shows excessive corner rounding |
| [WebAssembly targets](wasm/README.md) | Cross-compile FPAS to wasm32 for freestanding modules, WASI commands and browser applications with CUI |

Use the [documentation index](../README.md) to find implemented language, SDK and tool behavior.
