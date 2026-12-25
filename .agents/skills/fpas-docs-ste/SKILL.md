---
name: fpas-docs-ste
description: Write and review native FPAS Markdown in Simplified Technical English. Check terminology, examples, links, and source backlinks.
---

# FPAS documentation style

Use this skill for first-party Markdown. Follow [AGENTS.md](../../../AGENTS.md).
Use the [agent reference](../../../docs/pascal/agents/README.md) to find native FPAS syntax and tools.

## Choose the owner

Use the [documentation index](../../../docs/README.md) to find the page that owns the subject.
The [handbook](../../../docs/pascal/README.md) describes language behavior. The [grammar](../../../docs/specs/grammar.ebnf) defines syntax.
The [native compiler guide](../../../docs/pascal/program-structure/compiler/native-compiler.md) describes the implementation.
Keep agent guides short and link to the owner for details.

## Write and verify

1. Write in English and document implemented behavior. Keep one subject per file and each Markdown file under 500 lines.
2. Start the page with one level-one heading. Keep existing headings when other pages or source headers link to them.
3. Use active voice, one action per step, and one fact per descriptive sentence. Put conditions before results.
   Aim for at most 20 words in procedural sentences and 25 in descriptive sentences.
4. Use the [project terminology](references/terminology.md). Use `must` for requirements and `can` for optional behavior.
5. Use `pascal` for FPAS, `sh` for shell commands, `json` for manifests and reports, and `text` for console output.
   Follow the [documentation test conventions](../../../docs/pascal/program-structure/build/documentation-examples.md) for fragments and expected output.
   Run the documentation tests after editing an example.
6. Open each changed relative link and check its heading. A first-party source file links from its first comment to its owning page with the label `Documentation`.
   That page links back to the exact source file. Update both links after moving a file.
7. Run `git diff --check` and inspect the changed examples and links.

## Getting-started examples

Make each practical getting-started example runnable from an empty directory with the published SDK.
Show the file layout, complete manifests, source files, commands, and expected result.
Explain likely mistakes where readers make the decision.
For SDK guides, verify the example from the output of `fpas doc` without repository files.
