---
name: fpas-cui-update
description: Audit or integrate a changed CUI release, fork snapshot, ABI or API in native FPAS. Trace C declarations and behavioral changes through bindings, renderer, host, tests, galleries and docs. Use fpas-widget for adding a control against an unchanged CUI version.
---

# Update the native CUI integration

Read [project rules](../../../AGENTS.md), the [snapshot manifest](../../../third-party/cui/UPSTREAM.md),
[native window loop](../../../docs/pascal/std/ui/gui/host.md#native-window-loop), [C import rules](../../../docs/pascal/language/functions/c-imports.md)
and [widget inventory](../../../docs/pascal/std/ui/inventory.md).
Respect a review-only request. A request to adapt bindings to an already updated header does not require another vendor upgrade.

## Establish the baseline

1. Inspect the worktree and identify the installed source pair, its recorded revision and the intended target.
   Verify both SHA-256 values against the manifest. Investigate local changes before replacing files.
   Use an unambiguous target from the request or checkout. Resolve conflicting revisions before vendoring.
2. Compare the old and new header and implementation from the same revisions.
   Inspect the fork differences, relevant release notes, original widgets, tests and gallery code when available.
   Record the source of each comparison. If the target is missing, report that gap and finish the local inventory.
3. For each changed symbol, record the old and new contract, affected FPAS consumers, required action and verification.
   Include removed and renamed declarations, new options, changed defaults, return flags, focus, clipping and event timing.
   Check source behavior even when the signature matches.

## Check the ABI and host

- Search the entire checkout for each changed symbol, including generated source strings, fixtures and scripts.
  For example, [the CLI loader test](../../../tests/fpas/compiler/conformance/cli/run.fpas) embeds `cui_create`.
  Check [core imports](../../../src/fpas/std/ui/gui/cui/bindings.fpas),
  [navigation imports](../../../src/fpas/std/ui/gui/navigation/native.fpas), the host and native parity tests.
  Trace aliases through [rendering](../../../src/fpas/std/ui/gui/rendering/frame.fpas) and
  [public views](../../../src/fpas/std/ui/gui/views.fpas). Include MapView, options, encoders, examples and tests.
- Check struct order, size, alignment, padding, enum ordinals, flag bits, bool and size_t widths,
  callback signatures, nullability, ownership and string capacities. Check by-value returns and nested option records.
  Compare C and FPAS layout on each affected target when an ABI changes. A successful link cannot detect a shifted field.
- Check [layout encoding](../../../src/fpas/std/ui/gui/cui/layout.fpas), scroll requests, editor buffer ownership,
  ID scopes, begin/end balance and message dispatch. Verify whether a C convenience macro maps to an exported function.
- Preserve the loop-form window contract. Check live-frame callback registration and removal, cross-thread wake,
  close interception and one-shot close requests. Draw the committed view during live resize without dispatch.
  Join workers before destroying the window. A replacement API must preserve these behaviors.
  If a required API is missing, identify an equivalent or a matching revision before adopting the snapshot.

## Integrate an authorized update

Obtain the matched amalgamation from the selected revision using its upstream generation instructions.
Keep temporary checkouts and outputs in the project scratch area according to the host rules.
Replace `third-party/cui/upstream/cui.h` and `cui.c` together. Preserve LF endings.
Update the revision, version, generation procedure, SHA-256 values, licenses and upstream comparison in the manifest.
Review the [native build](../../../src/fpas/compiler/compiler/cli/commands/sdk/native.fpas), the [CUI core markers](../../../src/fpas/compiler/compiler/cli/commands/sdk/cui/core.fpas) (omitting `cui_render_gl.c` with `CUI_NO_APP`), exported symbols and packaged notices.
Follow the project's approval rule before adding any third-party DLL.

Update affected private bindings and adapters together. Keep public behavior consistent with the new contract.
Remove obsolete paths. Avoid silently exposing every new upstream symbol.
For a public widget change use fpas-widget, update the inventory, examples and native captures,
and record unsupported options. Assess terminal impact only for affected shared behavior or useful workflows.
A new CUI option does not imply a matching TUI feature.

## Rebuild and verify

Limit widgets and options to the pinned CUI API. Verify changed GUI scenes against the matching
upstream gallery revision with zero differing RGBA pixels. Report missing comparisons as unverified.

- Follow [bootstrap](../../../docs/pascal/program-structure/build/bootstrap.md) to rebuild the shared library and republish the SDK.
  Use native Windows tools and a Linux filesystem checkout for WSL. Verify the loaded library comes from that build.
  Compare expected imports with the built exports using `dumpbin /exports` or `nm -D --defined-only` as appropriate.
- Test the changed contract with a small behavior or layout regression. Run the native renderer and MVU tests.
  Include window events, wake and close tests when the host changes.
  Compare [direct CUI calls](../../../tests/native/gui/parity.fpas) with the SDK renderer.

```sh
fpas test --filter DrawsAndEditsWithCuiWithoutAWindow tests/native/native-tests.fpasproj
fpas test --filter FindsTheSdkSharedLibraryWithoutOpeningAWindow tests/fpas/compiler/unit/compiler-tests.fpasproj
fpas test tests/fpas/std/ui/mvu-tests.fpasproj
fpas test --filter Documentation tests/fpas/compiler/unit/compiler-tests.fpasproj
```

- Run affected TUI tests when changing shared code. Follow the platform verification requested for the update.
  Recheck hashes, licenses, line endings and the final diff. Separate baseline failures from regressions using comparable runs.
  Report old and new revisions, API and ABI decisions, omitted features, platform results and any remaining risk.
