# TrueType fonts in FPAS

This proposal adds a TrueType loader and atlas generator to `Std.Graphics.TrueType`.
All phases are open.
[Game controls and text](../../pascal/std/game/ui.md) describes the existing bitmap and proportional text paths.

## Distribution

FPAS must ship no font file, embedded font bytes, downloaded font or prebuilt TrueType atlas.
Apply this rule to the SDK, examples, pilot application and test data.
Keep the existing built-in 5×7 bitmap fallback.
Generate small synthetic table data in FPAS tests and use installed fonts for optional integration checks.

Applications can supply bytes, select a file or request a local font family.
Keep all parsing and rasterization in FPAS.
Use existing operating system facilities for file access.
Require no language change, third-party library, font service, command-line tool or external shader compiler.

## Work order

| Phase | Deliverable | Completion check |
| --- | --- | --- |
| 1 | [Parser](parser.md) and [loading](loading.md) | Byte, file and system loads agree on the same face. Windows and Linux tests cover missing fonts and invalid data. |
| 2 | [Coverage atlas](rasterizer.md) | Compare coverage against an independent reference. Draw packed glyphs at 1:1 with the existing sprite shader. |
| 3 | [Game UI](game-ui.md) | Replace the pilot's static font atlas and hand-written metrics. Verify proportional text and the no-font path. |
| 4 | [Linear sampling](rendering.md#phase-4-linear-sampling) | Scale a coverage atlas while pixel art retains identical nearest-filtered output. |
| 5 | [Signed distance fields](rendering.md#phase-5-single-channel-sdf) | Compare quality, generation time, memory and frame times with phase 4 before choosing a default for scaled text. |
| 6 | [Conditional MSDF evaluation](rendering.md#phase-6-decision) | Proceed only if measured single-channel limitations justify the extra complexity. |

Phases 1 to 3 deliver usable text without Vulkan changes.
Keep the [graphics namespace](../../specs/std-namespaces.md) independent of game types.
Expose the public unit in the SDK and document its API when implementing it.

## Supported scope

Target static, single-face TrueType files with `glyf` outlines, horizontal layout and precomposed Latin text.
Support Unicode scalar lookup, composite outlines and optional horizontal `kern` pairs.
Mapping a scalar does not guarantee that the selected face or atlas contains it.

Exclude collections (`.ttc`), variable fonts, CFF and CFF2 outlines, bitmap-only fonts and color rendering.
Do not run font bytecode or implement shaping, ligatures, bidirectional layout, `GSUB` or `GPOS`.
