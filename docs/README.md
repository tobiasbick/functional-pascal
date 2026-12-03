# Documentation

Functional Pascal targets the CLR directly. Start with the handbook to write
programs, the agent reference for focused authoring guidance, or the development
workflow to work on the compiler/toolchain.

To navigate from code, follow the `Documentation` link at the top of a source
file. The target page links back to the implementation, either in its text or
under **Source files**.

| Area | Entry point |
| --- | --- |
| Language, projects, interop, libraries, and user tools | [Pascal handbook](pascal/README.md) |
| Compact authoring guidance and verified examples | [FPAS for agents](pascal/agents/README.md) |
| Repository task skills | [Authoring](../.agents/skills/fpas-authoring/SKILL.md), [projects](../.agents/skills/fpas-projects/SKILL.md), [documentation (STE)](../.agents/skills/fpas-docs-ste/SKILL.md), [CUI upstream](../.agents/skills/cui-upstream/SKILL.md) |
| Repository commands and application SDK bootstrap | [Development workflow](build/development.md) |
| Single-file Windows/Linux compiler, offline SDK export and asset caches | [Compiler distribution](build/distribution.md) |
| Native AOT, apphosts, application bundles and signing | [Application publishing](build/publishing.md) |
| Independent FPAS/C# consumer, local SDK package, and deployment files | [Standalone SDK walkthrough](build/standalone-sdk.md) |
| Project boundaries, compilation, closures, async, and symbols | [Compiler architecture](architecture/README.md) |
| Test organization and verified behavior | [Tests](../tests/README.md) and [coverage map](../tests/coverage.md) |
| Language/CLR/CLI/MSBuild requirements compared with implementation and proof | [Baseline comparison](baseline-comparison.md) |
| Parser-facing grammar | [Syntax specification](specs/syntax.md) |
| Public CLR identities and language lowering | [CLR mapping](specs/clr-mapping.md) |
| Project, dependency, diagnostic, incremental, and output contracts | [MSBuild specification](build/msbuild.md) |
| Proposals, deferred work and open gaps | [Future documents](future/README.md) |
| Missing baseline work and deferred proposals | [Language gaps](future/language-gaps.md) |
| Agent tooling wishes awaiting joint review | [Agent wishes](future/agent-wishes.md) |
| Desktop GUI, shared widgets and terminal UI | [UI handbook](ui/README.md), [shared MVU model](ui/mvu/README.md) |
| FPas-Amp audio playback, metadata, playlists and cover decoding | [FPas-Amp media libraries](../apps/fpas-amp/doc/media/README.md) |
| Implemented CUI widgets, gallery acceptance and terminal coverage | [CUI widget inventory](cui-widget-inventory.md) |
| GUI host, desktop publishing and application examples | [Desktop GUI application gaps](future/gui-app-gaps.md) |
| Reproducible timing, traces, counters and failure dumps | [Measurements](pascal/tools/benchmarks.md), [diagnostic workflows](pascal/tools/diagnostic-workflows.md) |
| Batch and DAP debugging | [Debug guide](pascal/tools/debugging.md), [batch reports](pascal/tools/batch-debugging.md), [core](architecture/debugger-core.md) |
| Shared analysis and language server | [Language-server contract](pascal/tools/language-server.md), [workspace architecture](architecture/workspaces.md) |
| VS Code project workflows and refactorings | [Extension guide](../src/VSCode/README.md), [checked refactorings](pascal/tools/refactoring.md#vs-code-refactorings) |

Each rule has an owner: the handbook describes language behavior, the grammar
defines syntax, and the CLR/MSBuild specifications define emitted and build
contracts. Architecture explains implementation choices; the coverage map points
to verification. Examples illustrate those contracts and do not add features.
