# Tooling, documentation, and SDK adoption

This plan covers CLI integration (`fpas fmt`, `fpas doc`, `fpas query`), handbook documentation, and the first measured SDK hotspots for `.fpasm`.
Return to the [`.fpasm` overview](README.md) for architectural goals and phase ordering.

## CLI integration

### Canonical formatter (`fpas fmt`)

`.fpasm` has a flat, line-oriented grammar, so formatting needs no line-wrapping rules:

- Extend `Compiler.Cli.Format.Sources` and [check.fpas](../../../src/fpas/compiler/compiler/cli/format/check.fpas) to include `.fpasm` files in files, directories, projects, and workspaces.
- Format unit headings, annotations, and signatures with the existing FPAS rules.
- Indent `block` labels by two spaces inside `begin ... end`. Indent instructions and terminators by four spaces. Put one space after `,` and `:`. Keep `#if` directives and `//` comments.
- Run `bin/fpas fmt --check` on every tracked `.fpasm` file before a commit.

### Documentation and source queries (`fpas doc` and `fpas query`)

- Extend [catalog.fpas](../../../src/fpas/compiler/compiler/cli/docs/catalog.fpas) so `fpas doc Unit.Name` and `fpas doc --search` list public `.fpasm` routines and their leading `//` comments like `.fpas` routines.
- List a variant set as one routine and add its feature variants as a note.
- Mark routines that contain unchecked operations, so reviewers find the trust boundaries.
- Support go-to-definition and symbol queries across `.fpas` callers and `.fpasm` declarations in `compiler-refactor`.

## Documentation deliverables

Follow `fpas-docs-ste` and add `// [Documentation](...)` links in both directions for all new compiler and SDK files:

| Page | Content |
| --- | --- |
| `docs/pascal/program-structure/compiler/fpasm.md` | Complete `.fpasm` specification: grammar, boundary types, safety model, aliasing and float rules, mnemonic reference, feature variants, and verification rules. |
| `docs/pascal/agents/fpasm.md` | Short agent guide (`fpas doc fpasm`): when to use `.fpasm` instead of `.fpas`, Struct-of-Arrays buffers, the portable fallback pattern, one checked span example, one feature-variant example, and common diagnostic fixes. |
| [docs/specs/grammar.ebnf](../../specs/grammar.ebnf) | `.fpasm` grammar section. |
| [compiler-source.md](../../pascal/program-structure/build/compiler-source.md) and [native-backend.md](../../pascal/program-structure/compiler/native-backend.md) | Links to every new `Compiler.Syntax.Fpasm.*`, `Compiler.Semantic.Fpasm.*`, `Compiler.Lowering.Fpasm`, `Compiler.Ssa.Passes.Intrinsics`, and `Compiler.Backend.X64.*` source file. |
| [Std.Math.Bits](../../pascal/std/math/bits.md) | Generic signatures and the release-build lowering from phase 0. |

## First SDK bottleneck targets

Adopt `.fpasm` in the SDK only where `fpas profile run` or a benchmark in `benchmarks/` shows a measurable gain.
First check whether the vectorizer or a phase 0 intrinsic reaches the same gain in `.fpas`.
Each `.fpasm` kernel keeps a portable `.fpas` unit with the [fallback pattern](README.md#portable-fallback-pattern).

| Order | Target | Why `.fpasm` | Phase |
| --- | --- | --- | --- |
| 1 | SHA-256 block compression (`Std.Crypto.Hash`) | No `.fpasm` needed. Uses 32-bit rotates and wrapping adds from phase 0. | 0 |
| 2 | PNG row reconstruction ([rows.fpas](../../../src/fpas/std/graphics/png/rows.fpas)) | Sub, Average, and Paeth have dependencies between neighboring pixels. The vectorizer rejects them. Up and Sub use `v16u8` with `paddb`. | 2 and 3 |
| 3 | Byte scanning (`IndexOfByte`, line splitting, UTF-8 validation) | Needs lane masks and early exits. | 3 |
| 4 | Audio PCM mixing with saturation (`Std.Audio`) | Only where the vectorizer cannot handle the clamp or the integer PCM conversion. | 3 |
| 5 | Lock-free primitives | Atomic compare-and-swap and `cpu.pause`, only if worker-pool measurements in [runtime-gaps.md](../runtime-gaps.md) require them. | 2 |

For each SDK kernel, add a differential property test in `tests/native/`.
It compares the `.fpasm` output bit-for-bit with the portable `.fpas` unit.
Use aligned, unaligned, empty, single-element, and odd-tail inputs.
Run each test under unset `FPAS_SIMD` and under `FPAS_SIMD=sse2`.
