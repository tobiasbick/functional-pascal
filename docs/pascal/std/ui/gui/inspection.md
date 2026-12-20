# More developer tools

Create a [Developer scene](developer.md) for each tool. Use a stable ID for each scene.
Use zero-based indices for rows. Keep edits from `Changed` in the application model.

## Inspect code and tests

- Give `Tests` the suites and tests in tree order. Start at depth zero. Increase depth by at most one per row. Use `TestAction` to activate a row or request a run.
- Give `Stack` the frames in call order. Mark library frames with `LibraryCode`. Set `First` to the first line number of each source excerpt. Read the selected frame from `FrameClicked`.
- Give `Blame` one revision index per source line. Supply Unix seconds for each commit and for the current time. Use `RevisionClicked` to open a commit.
- Give `Coverage` a path and totals for each file. Each hit count must be between zero and the total. CUI groups files by folder. The binding keeps the paths in widget storage across frames. Use `FileOpened` to open a file.

## Edit and inspect data

- Give `Regex` up to 127 UTF-8 bytes for the pattern and 1023 for the subject. Combine the flags for case-insensitive matching (1), multiline anchors (2) and dot across lines (4). Read the text, flags, validity, match count and error from `Matched`.
- Give `RequestBar` a URL of up to 255 UTF-8 bytes and a separate ID for the parameter table. Use `Requested` to store the changes and handle Send and Cancel. The widget sends no network requests.
- Give `Api` a list of endpoints. Set the selected index to −1 to close the details. Read the selection and the index for Try it from `EndpointChanged`.
- Give `Flags` up to eight environments. Supply one switch and one percentage from 0 to 100 for each environment in each row. Both 0 and 100 mean everyone. Apply `FlagChanged` to the specified row and environment.
- Give `Uptime` the date of the last sample. Use fractions from 0 to 1 for daily availability. A negative value marks a day without data.
- Give `Histogram` the start time in Unix seconds and a positive bucket duration in seconds. Use the same number of buckets for all series. Store the bounds from `RangeChanged`.

[Native layouts](../../../../../src/fpas/std/ui/gui/developer/inspection/native.fpas) ·
[CUI imports](../../../../../src/fpas/std/ui/gui/developer/inspection/api.fpas) ·
[Data conversion](../../../../../src/fpas/std/ui/gui/developer/inspection/rows.fpas) ·
[Widgets and events](../../../../../src/fpas/std/ui/gui/developer/inspection/widgets.fpas)
