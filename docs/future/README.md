# Proposals and open gaps

Use this index for open work and deferred decisions. The [handbook](../pascal/README.md) describes implemented behavior.

| Topic | Scope |
| --- | --- |
| [API clients and real-time media](api-clients/README.md) | Audio, WebRTC, SIP and interoperability tests |
| [Bootstrap performance and code size](bootstrap-performance.md) | Measure C compilation, runtime and compiler builds, and SDK publication |
| [Build performance](build-performance.md) | Shorter compiler and runtime edit cycles, unit reuse, bootstrap time and compiler memory use |
| [Canonical syntax gaps](canonical-syntax-gaps.md) | Closure semicolons, single-quoted interpolation, Printable formatting and duplicate syntax forms |
| [CUI upstream bugs](cui-upstream-bugs.md) | Verify symptoms and search existing reports before filing |
| [CUI pull request checklist](cui-checklist.md) | Check regressions and evidence for a proposed upstream fix |
| [Dogfooding gaps](dogfooding-gaps.md) | Gaps found in FPAS applications and tests |
| [Agent-friendly tooling review](agent-reviews.md) | Deferred language, CLI, documentation, standard library and dependency proposals |
| [GUI behavior tests](gui-behavior-tests.md) | Test the public GUI driver and isolated widget behavior |
| [Language and compiler gaps](language-gaps.md) | Owned-resource error mapping, reserved enum variant names and copies across calls |
| [Native shared and static libraries](native-libraries.md) | Build libraries from FPAS units and generate FPAS bindings and C headers |
| [Pure function gaps](pure-functions-gaps.md) | Generic callbacks, simulation state, call substitution, check times and compiler lint findings |
| [Runtime gaps](runtime-gaps.md) | Native targets, static ELF linking, deferred execution features and unchecked FPASM pointers |
| [Standard library gaps](std-gap.md) | Resource recovery, allocation costs, property shrinking and deferred API decisions |
| [Standard library roadmap](std/README.md) | Eleven phases for functional APIs, streams, text, data, services, system integration, testing and media |
| [TrueType gaps](truetype-gaps.md) | Reconsider multi-channel signed distance fields only if an application shows excessive corner rounding |
| [WebAssembly gaps](wasm-gaps.md) | Browser widgets, accessibility, file access, gallery tests, hardware measurements and portable math |

Use the [documentation index](../README.md) to find implemented language, SDK and tool behavior.
