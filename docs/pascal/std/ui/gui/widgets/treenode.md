# TreeNode

Expand a tree branch.

![Data display with TreeNode](../images/data.png)

## Example

[View context](../README.md#example-context) · [Data display](../data.md)

```pascal fragment=gui-view
  const Sample: View := View.TreeNode(
    'src', 'src', true, function(Value: boolean): string;
    begin
      return 'toggle';
    end function, [View.TreeLeaf('main', 'main.c', '', false, None)]
  );
```

## Interaction and focus

Supply an ID, a title, an open flag, a boolean handler and child views.
Click the row or focus it and press Enter. Right opens the branch. Left closes it.
The handler receives the proposed state. Use distinct child IDs within each scope.

[Source](../../../../../../src/fpas/std/ui/gui/data/widgets.fpas) ·
[Native tests](../../../../../../tests/native/gui/datachecks.fpas)
