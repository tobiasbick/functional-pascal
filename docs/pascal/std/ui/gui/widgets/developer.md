# Developer

Inspect traces, requests, graphs, jobs or diagnostics. Edit headers, filters or a schedule. Check keyboard shortcuts.

![Developer tools with the sample trace and editors](../images/developer.png)

## Example

[View context](../README.md#example-context) · [Data and events](../developer.md)

```pascal fragment=gui-view
  const Sample: View := View.Developer(
    Dev.Scene(
      Id := 'backup',
      Content := Dev.Item.Schedule('30 9 * * 1-5', 1794211200, true, 3),
      Changed := function(Value: Dev.Event): string;
      begin
        return 'schedule changed';
      end function
    )
  );
```

## More developer tools

Use the [inspection controls](../inspection.md) to inspect code and service data.
Fold a suite or open a stack frame. Hover over the gutter to highlight a commit.
Click a column to sort coverage. Edit the expression or URL and check the result.
Select an endpoint to see its parameters. Change a flag in one environment.
Hover over a day to inspect availability. Drag across time buckets to select a range.

```pascal fragment=gui-view
  const Sample: View := View.Developer(
    Dev.Scene(
      Id := 'rx',
      Content := Dev.Item.Regex('[0-9]+', 'Order 42', 0),
      Changed := function(Value: Dev.Event): string;
      begin
        return 'regex changed';
      end function
    )
  );
```

![More developer tools on the desktop](../images/inspection.png)

## Interaction and focus

Click a control to focus it. Drag the trace to pan or hold Shift and drag to measure a range.
Use the wheel over the ruler to zoom. Select a request and use Up and Down to change rows.
Hover over a node to highlight its neighbors. Press F to fit the graph.
Click a commit or job to select it. Filter diagnostics and press Enter to activate one.

Type in the empty header row to add a pair. Click the lock to mask its value.
Choose All or Any for each query group. Select a schedule preset or edit the cron text.
Select a modifier group to check shortcut conflicts.

[Source](../../../../../../src/fpas/std/ui/gui/developer/widgets.fpas) ·
[Native checks](../../../../../../tests/native/gui/devchecks.fpas)
