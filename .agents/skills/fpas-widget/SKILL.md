---
name: fpas-widget
description: Create, port or extend native FPAS widgets for Std.Ui.Gui or Std.Ui.Tui. Use for widget design, CUI control integration, terminal adaptation, SDK examples, interaction tests and widget reference pages. For a change to the vendored CUI API, use fpas-cui-update.
---

# Build an FPAS widget

Read [project rules](../../../AGENTS.md), the [UI handbook](../../../docs/pascal/std/ui/README.md)
and the [inventory](../../../docs/pascal/std/ui/inventory.md). Keep the requested hosts and scope.
For an assessment, report findings without changing files.

## Decide what to expose

Only implement widgets, options and behavior present in the pinned CUI version.
Identify the upstream API and gallery example first. Report missing support and leave it out.
Use the [behavior matrix](../../../docs/pascal/std/ui/behavior.md) to select SDK tests.

1. Describe the user's task, the input, the visible result and the state that must survive a redraw.
2. Check both public View enums, the SDK examples and [CUI declarations](../../../third-party/cui/upstream/cui.h).
   A sample built from links and text is an application composition. A private import alone provides no public widget.
3. Identify the smallest reusable interface. Use existing composition if it covers the task.
   Keep the model value, identity and typed proposal separate. Keep application rules in Update.
4. Inspect the matching upstream implementation and gallery use.
   Record supported options, defaults, input results and omissions. Use local sources for private work.
   Preserve the example's purpose and sample data where practical.

## Decide terminal scope per feature

A terminal widget can support a strict subset of the desktop API.
Do not require every CUI widget or option on the terminal.
For each relevant feature, choose **support**, **adapt** or **omit**. Explain the decision in the inventory or widget page.

- At 80 × 25 over SSH, can a user discover, reach, operate and leave the control with the keyboard?
  Can they read the result, errors and current focus after scrolling or resizing?
- Preserve essential values and actions. Replace dragging with step keys or numeric entry when that meets the task.
  Replace a hover hint with a visible label when the information matters.
- Omit decorative motion, pixel styling and pointer-only affordances that add no terminal value.
  Keep a freeform canvas desktop-only when accurate pointing is essential.
  A new terminal interaction needs its own meaningful test. A screenshot of a desktop control does not provide one.
- Distinguish an intentional omission from a missing required action. Report an unmet user requirement explicitly.

## Implement the chosen hosts

### Desktop

Follow [Views](../../../src/fpas/std/ui/gui/views.fpas) through [MapView](../../../src/fpas/std/ui/gui/mapping.fpas),
[draw dispatch](../../../src/fpas/std/ui/gui/rendering/dispatch.fpas)
and the relevant widget adapter. Map callbacks, child messages and scope IDs. Never expose a C pointer in the public view.
Use the [C import contract](../../../docs/pascal/language/functions/c-imports.md) for private declarations.
Match native value widths, option defaults, lifetimes and begin/end rules. Follow the existing frame text and owned editor buffer patterns.
Validate ranges before narrowing. Reject invalid IDs and NUL text consistently.
Collect messages during normal drawing. A live resize must only redraw the committed view.
Keep public units directly in `src/fpas/std/ui/gui/` and private units in topic subdirectories.
The [native test fixture](../../../tests/native/gui/host.fpas) stages nested units automatically.

### Terminal

Follow [Views](../../../src/fpas/std/ui/tui/views.fpas),
[measurement and placement](../../../src/fpas/std/ui/tui/layout.fpas),
[painting and targets](../../../src/fpas/std/ui/tui/frames.fpas) and
[event routing](../../../src/fpas/std/ui/tui/headless.fpas).
Keep the interactive and test hosts consistent.
Measure display cells, preserve complete graphemes and clip hit areas. Keep IDs stable across redraws.
Verify focus recovery, disabled states and conflicts between shortcuts and text entry. Avoid idle polling.

## Verify each behavior

Update the [behavior matrix](../../../docs/pascal/std/ui/behavior.md) for each affected constructor.
Keep one row per host and constructor. Link the primary test procedure by name.
For each terminal decision, give the reason and specify which options apply.
A whole widget can be unsuitable. For Omit, leave the terminal test empty with an em dash.
For Support, link the terminal widget test. For Adapt, link the SDK test for the underlying operation.
Keep application workflows and their tests in the application project.

- Replay the same events in independent direct CUI and FPAS contexts for changed GUI controls.
  Check the event frame, the message count and value, the committed state and the next frame.
  Repeat the action. Cover focus, disabled controls, cancellation and limit values where applicable.
  Check geometry, styles and clipping for passive views. Use matching CUI frames for visual comparisons.
- Test each retained TUI action with the keyboard at 80 × 25 and 56 × 25 cells.
  Check focus, cell content and style, clipping, wide glyphs, resize and state after navigation.
  Check mouse targets when available. Apply these checks to composed views too.
- Run the linked tests. A source link, a successful build or an image alone cannot verify input.
  Record missing checks explicitly. If a failure also occurs in direct CUI, use the
  [upstream skill](../cui-upstream/SKILL.md) and the [local bug list](../../../docs/future/cui-upstream-bugs.md).
  Keep reports local until the user authorizes publication.

## Demonstrate and verify

- Add a focused [SDK example](../../../examples/std/ui/) for a common action and a useful boundary.
  Do not count a heading, mockup or silent no-op as an implementation.
- Exercise the real path from input to message, committed model and rendered result.
  For GUI controls, test MapView, focus, repeated IDs in separate scopes, pointer and keyboard behavior,
  dismissal or disabled states where applicable. Use the native headless driver for CUI behavior.
  For TUI controls, add frame and headless tests plus a keyboard-only terminal workflow at 80 × 25 and a narrower width.
- Use fpas-docs-ste. For each new View constructor add a lowercase page under
  `docs/pascal/std/ui/<host>/widgets/`. Link it from the host README and inventory using the exact constructor name.
  Include purpose, parameters, defaults, typed messages, keyboard and pointer behavior, focus, limits, source and tests.
  Include a checked [Pascal example](../../../docs/pascal/program-structure/build/documentation-examples.md#widget-coverage).
  Capture a real widget state into the host's images directory.
  Verify the image at its displayed size. For an invisible layout node, explain the visible effect in context.
- Use the SDK built from the changed sources. Check `fpas env` before testing. Run applicable suites from the repository root.

```sh
fpas test tests/fpas/std/ui/mvu-tests.fpasproj
fpas test --filter DrawsAndEditsWithCuiWithoutAWindow tests/native/native-tests.fpasproj
fpas test tests/fpas/std/ui/tui-tests.fpasproj
fpas test --filter Documentation tests/fpas/compiler/unit/compiler-tests.fpasproj
```

Compare matching CUI and SDK frames at the same size, scale and theme.
Report missing reference coverage explicitly. Test terminal adaptations by cells and behavior.
Report the delivered host behavior, deliberate exclusions, commands run, platforms and any unverified paths.
