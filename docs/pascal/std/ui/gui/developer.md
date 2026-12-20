# Developer tools

Import `Std.Ui.Gui.Developer` as `Dev`. Pass a scene to [Developer](widgets/developer.md).
Give the scene a local ID. Convert the events from `Changed` to application messages.
Keep the proposed data in your model. Live resize frames discard changes.

See [More developer tools](inspection.md) for tests, code inspection, requests, flags and service data.

## Inspect data

Use zero-based indices. Set the selection to −1 to clear it. Supply nonempty lists of up to 65535 items.
Keep text free of embedded null characters. Use CUI tones 0 through 8 for markers and graph nodes.
For spans with the same track, depth and start time, put the longest span first.

| Item | Input | Result |
| --- | --- | --- |
| `Trace` | Lanes, spans sorted by track, depth and start time, and optional markers. Times use seconds. A range with finish at or before start fits the data. | `Inspect` returns the selection, folds, visible range, scroll position and measurement. |
| `Waterfall` | Requests with six durations in seconds for queue, DNS, connection, TLS, wait and download. Give document and page load times. | `SelectRow` returns the request index. |
| `Graph` | Nodes and directed edges. Each endpoint identifies a node. | `SelectRow` returns the node index. |
| `History` | Newest commit first. Each parent follows its child. Use −1 for a missing parent. | `SelectRow` returns the commit index. |
| `Pipeline` | Stage names and jobs. Status codes 0 through 5 mean pending, running, passed, failed, skipped and canceled. Use −1 for an unknown duration. | `SelectRow` identifies the job. |
| `Problems` | Diagnostics with severity 0 through 3 for error, warning, information and hint. | `OpenProblem` identifies the activated diagnostic. CUI keeps the filters. |

For a request, node or commit, check `Activated` to distinguish activation from selection.
Set `Timeline.ClockEpoch` to the Unix time in seconds at trace time zero.
The ruler shows local time, or UTC when `Utc` is true. Zero keeps elapsed time.
Selections and measurements always use relative seconds.

The trace and history use 320 points of height. The waterfall and dependency graph use 340 points.
The problems list uses 300 points. The pipeline adjusts to the jobs.

## Edit data

For `Headers` and `Query`, set a capacity from 1 through 65535. Include room for new rows.
Set `ReadOnly` to prevent edits. Count UTF-8 bytes before the terminating null.

- `Headers` accepts keys up to 63 bytes and values up to 255 bytes. Commit the rows from `Pairs`.
  `Secret` masks the display. The value stays in memory as plain text.
- `Query` takes fields and rules in preorder. Start with a group at depth zero.
  Each child increases depth by one. A group matches all children unless `Any` is true.
  Field kinds 0 through 3 mean text, number, choice and boolean. Supply choices for kind 2.
  Use operator indices 0 through 5 for text and numbers or 0 and 1 for choices and booleans.
  Each value holds up to 63 bytes. Set `Preview` to show the sentence. Commit the nodes from `Rules`.
- `Schedule` accepts a cron expression up to 63 bytes. Set `Now` in Unix seconds and choose UTC or local time.
  Show up to ten future runs or use zero to hide the list. Read the expression, validity and next run from `Scheduled`.
- `Keymap` groups bindings by category. Use CUI key codes and modifier masks.
  For example, 2 selects Ctrl and 3 selects Ctrl+Shift. Read the modifier mask, clicked key and conflict count from `Keys`.

[Types](../../../../../src/fpas/std/ui/gui/developer.fpas) ·
[Validation](../../../../../src/fpas/std/ui/gui/developer/validation.fpas) ·
[Frame data](../../../../../src/fpas/std/ui/gui/developer/rows.fpas) ·
[Native layouts](../../../../../src/fpas/std/ui/gui/developer/native.fpas) ·
[CUI imports](../../../../../src/fpas/std/ui/gui/developer/api.fpas) ·
[Renderer](../../../../../src/fpas/std/ui/gui/developer/widgets.fpas) ·
[Test data](../../../../../tests/native/gui/devdata.fpas) ·
[Behavior tests](../../../../../tests/native/gui/devchecks.fpas)
