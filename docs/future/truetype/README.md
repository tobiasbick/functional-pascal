# Zero-dependency TrueType font renderer

This proposal covers a pure FPAS TrueType (`.ttf`) parser, atlas generator, and Vulkan text renderer with no external dependencies.
All phases are open. Use [Game controls and text](../../pascal/std/game/ui.md) for the implemented 5×7 bitmap font.

## Goal

Add proportional TrueType fonts with Unicode Latin support (including German umlauts) to `Std.Graphics` and `Std.Game.Ui`.
Follow the same pure FPAS pattern as [Std.Graphics.Png](../../pascal/std/graphics/png.md) and [Std.Graphics.Jpeg](../../pascal/std/graphics/jpeg.md).
Do not add a third-party DLL, C font library, or external shader compiler.

| Component | Responsibility |
| --- | --- |
| `Std.Graphics.TrueType` | Parse SFNT tables, map code points through `cmap`, decode simple and composite outlines, and expose font metrics. |
| Rasterizer and atlas packer | Flatten quadratic curves, produce anti-aliased alpha coverage or distance fields, and pack glyphs into one RGBA image. |
| `Std.Graphics.Vulkan` | Offer linear texture sampling and an optional SDF or MSDF fragment shader built in `Std.Graphics.Vulkan.Spirv`. |
| `Std.Game.Ui` | Measure and draw text with proportional glyph metrics while keeping the 5×7 bitmap font as fallback. |

## Scope

### Included

- TrueType outlines (`glyf` and `loca`) with quadratic Bézier curves.
- Composite glyphs with offsets, scales, and 2×2 transforms.
- Unicode mapping through `cmap` format 4, with optional format 12 for scalars above `U+FFFF`.
- Horizontal metrics (`hhea`, `hmtx`), vertical metrics (`OS/2` or `hhea`), and optional pair kerning (`kern`).
- Strict bounds, overflow, and recursion checks on all font bytes.

### Excluded

- TrueType bytecode hinting (`fpgm`, `prep`, and the hinting VM).
- OpenType CFF outlines (`.otf`).
- Complex text shaping (`GSUB`, `GPOS`, ligatures, and right-to-left scripts).
- Color fonts and multi-color emoji tables.

## Work order

| Phase | Deliverable | Completion check |
| --- | --- | --- |
| 1 | [TrueType parser](parser.md) | Unit tests decode metrics, `cmap` mappings, simple glyphs, and composite glyphs from a real `.ttf` file and reject malformed inputs. |
| 2 | [Anti-aliased rasterizer and atlas](rasterizer.md#phase-2-anti-aliased-coverage-atlas) | A shelf-packed RGBA atlas renders readable ASCII and German umlauts through the existing Vulkan sprite pipeline. |
| 3 | [Game UI integration](game-ui.md) | `Std.Game.Ui` measures and paints proportional text, and `apps/fpas-endless-game` shows umlauts without ASCII workarounds. |
| 4 | [SDF or MSDF shader and linear sampling](rendering.md) | A custom SPIR-V shader and linear sampler scale text cleanly across window sizes and zoom levels. |

Phases 1 through 3 deliver usable TrueType text without changing Vulkan shaders.
Phase 4 adds resolution-independent scaling, outlines, and soft shadows.

## Open decisions

- Choose single-channel SDF or three-channel MSDF for phase 4. See [distance-field trade-offs](rasterizer.md#distance-field-trade-offs).
- Decide whether to embed one default UI font or load `.ttf` files from application assets only.
- Check the font license before committing any `.ttf` test fixture or asset into the repository.

This proposal requires no FPAS language changes and no new third-party DLL.
