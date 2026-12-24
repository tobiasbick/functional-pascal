# Phase 3. Split unit interfaces from bodies and load runtime archives lazily

This phase eliminates the remaining warm-build frontend overhead: reading 526 syntax trees (2.06 s), deserializing 526 semantic bodies (4.34 s), running whole-program flow and effects checks (0.72–1.00 s), and eagerly decoding the full runtime archive on every build.

## Root causes in the current cache architecture

1. **Monolithic unit payloads:** In [Compiler.Semantic.Driver.Cache](../../../src/fpas/compiler/compiler/semantic/driver/cache.fpas), each `.unit-1` file and `std.units` entry stores syntax trees and full checked bodies (`Expressions`, `Places`, `References`, `Symbols`, `Closures`, `IndirectCalls`) together.
   [CheckCache.CheckUnits](../../../src/fpas/compiler/compiler/analysis/checkcache.fpas#L279-L410) decodes the full syntax tree during discovery and calls `SemanticCache.RestoreBody` for every unit in dependency order, even when that unit's machine code will be linked directly from `.fpobj` or `.fpstd`.
2. **Eager global symbol registry:** `SemanticCache.BuildRegistry` builds a string-keyed hash table over every symbol in all 526 units solely to rebind restored bodies.
3. **Whole-program flow and effects re-execution:** `Driver.FinishValidation` and `Driver.FinishEffects` walk all units on every build even when every unit has a valid `FlowValidated` summary and matching dependency stamp.
4. **Eager runtime archive decode:** [RuntimeArchive.Decode](../../../src/fpas/compiler/compiler/source/files/runtimearchive.fpas#L123-L194) parses all 1,200+ runtime members, code bytes, and fixup arrays on every build (`30 ms` on `hello.fpas`, ~10 % of a small build) even when `hello.fpas` links only a subset.
5. **Redundant SHA-256 verification:** [StdUnits.Lookup](../../../src/fpas/compiler/compiler/workspace/stdunits.fpas#L142-L168) hashes every unit payload with SHA-256 on every lookup, and `Source()` reads and hashes every unchanged source file instead of using the `.stat-cache` fast path first.

## Changes

### 3.1 Split `.unit-1` and `std.units` into Interface and Body sections

Bump `CheckCache.PayloadVersion` and split each cached unit record into two independently readable frames:

- **Interface frame (small, always loaded for imported units):**
  - Public and internal exported declarations (names, kinds, visibility, modifiers, spans),
  - Resolved type definitions and routine signatures (compact local type table),
  - Constant values needed by downstream `case` labels and subranges,
  - C import declarations and annotations,
  - Effect summary per exported routine (host effects, global accesses, contract-call restrictions),
  - Public interface digest (`Own`) and transitive dependency digest (`Dependencies`),
  - Generic template syntax slices (only for exported generic declarations, not the whole file).
- **Body frame (large, loaded on demand):**
  - Full syntax tree (`SyntaxBytes`),
  - Checked `Expressions`, `Places`, `References`, local symbols, and closures (`CheckedBytes`).

### 3.2 Load bodies lazily during `build` and `check`

1. During [Sources.Load](../../../src/fpas/compiler/compiler/semantic/driver/sources.fpas), check `.stat-cache` metadata (`size`, `identity`, `mtime`, `ctime`) before reading raw source bytes for unchanged files.
2. When an unchanged unit has a valid cache entry whose `Dependencies` match:
   - Restore only the **Interface frame** and **Flow/Effect summary**.
   - Do **not** decode `SyntaxBytes`, do **not** call `RestoreBody`, and do **not** add local symbols to `BuildRegistry`.
3. Load the **Body frame** only when:
   - The unit itself changed (or its `Dependencies` digest changed), so it must be re-checked,
   - A downstream unit instantiates a generic template from that unit (or load only the template slice stored in the Interface frame),
   - Lowering requires an uncached routine from that unit (for example in `--release` or `--debug` builds, or on a `.fpobj` miss),
   - A query or refactor command (`fpas query`, `fpas refactor`) inspects references inside that unit.

### 3.3 Make `FinishValidation` and `FinishEffects` incremental

- Skip re-walking `Flow.Validate`, `Rules.Instances.Check`, and `Effects.Sites.Walk` for units restored with `FlowValidated = true` and unchanged transitive dependencies.
- Propagate transitive effects across the cached per-routine effect summary graph instead of scanning every AST node in `Effects.Sites.Walk` (306 ms in the cold baseline and part of the 0.72–1.00 s `flow` step in warm builds).

### 3.4 Index `.fpar` runtime archives lazily

Update [Compiler.Source.Files.RuntimeArchive](../../../src/fpas/compiler/compiler/source/files/runtimearchive.fpas) (`FPAS ARC archive 2`) to mirror [UnitObject.OpenArchive](../../../src/fpas/compiler/compiler/ssa/unitobject.fpas#L387-L433):

1. Store a compact table of contents (member name, entry ID, signature, byte offset, byte length) with an index checksum.
2. On `EnsureLoaded()`, decode only the header and member table of contents.
3. Decode a member's `Code` and `Links` bytes on demand in [Archive.Link.Emit](../../../src/fpas/compiler/compiler/backend/x64/archive/link.fpas) when reachability selects that member.

This cuts startup cost for small builds (`hello.fpas`, unit tests, `fpas run`) where most runtime members are never linked.

### 3.5 Replace per-unit SHA-256 checks inside trusted bundles

Verify `std.units` and `<target>.fpstd` with one whole-file or index checksum on `Open()` instead of re-hashing each unit slice with SHA-256 on every `Lookup()`.
Use `.stat-cache` metadata before reading unchanged source files from disk, falling back to full reads when a file's `mtime` or `ctime` is unstable (within the process start window).

## Completion check

1. On a warm dev build of `fpas.fpasproj` (1 edited leaf file or new output path), verify:
   - `read` + `reuse` drops from 6.40 seconds to under 0.60 seconds.
   - `flow` drops from 0.72 seconds to under 0.15 seconds.
   - Total warm build wall time is under 2.0 seconds for both `fpas.fpasproj` and `apps/gui-gallery`.
2. On `hello.fpas`, verify cold dev build drops below 150 ms.
3. Run cache-invalidation tests (`tests/native/toolchain/cache.fpas`), private-body edit tests, interface-change propagation tests, and `fpas refactor` / `fpas query` tests to confirm no stale diagnostics or missed invalidations.
