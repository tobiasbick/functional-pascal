# CUI reproduction guide

Keep one case per directory. Start with the public headers from the tested CUI revision.
Use the same steps on the recorded source and the current upstream tree.

## Widget case

1. Create a CUI context with the software renderer. Check each creation result.
2. Set the viewport and scale. Record the font, theme and motion setting.
3. Submit the smallest widget tree between `cui_begin_frame` and `cui_end_frame`.
   Use stable IDs. Establish the initial layout before sending input.
4. Write down each event and frame boundary. Keep events in one frame when the symptom requires it.
   For an idle defect, record whether CUI requests another frame before forcing any redraw.
5. Read the public return value, model change or focus target.
   For a paint defect, render the draw data and compare the affected pixels with a known control case.
6. Print the expected and actual result. Distinguish setup failure from reproduction.
   Release the context, renderer and owned buffers on every exit path.

Use a window backend for focus, window state, DPI or operating system events.
Use a bounded process timeout for a hang. Record the last completed action.

## Evidence for a draft

| Field | Record |
| --- | --- |
| Source | Repository, exact SHA, clean or modified tree |
| Build | Compiler version, generator, flags, target and command |
| Environment | Operating system, backend, scale, viewport and relevant input settings |
| Steps | Minimal public API example or failing build command |
| Expected | Documented result or observed control case |
| Actual | Exact output and visible consequence |
| Comparison | Pinned and current upstream results, including checks that did not run |
| Search | Date, queries, issue and pull request links |

Return to the [reporting workflow](../SKILL.md).
