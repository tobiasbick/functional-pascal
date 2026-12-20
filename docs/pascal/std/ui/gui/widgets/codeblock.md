# CodeBlock

Show source code.

![Code with CodeBlock](../images/code.png)

## Example

[View context](../README.md#example-context) · [Code and JSON](../code.md)

```pascal fragment=gui-view
  const Sample: View := View.CodeBlock(
    'counter',
    'let n = 1;',
    Code.Block(Language := 'js', Title := 'counter.js', LineNumbers := true, HighlightFrom := 1)
  );
```

## Interaction and focus

Pass Id, Source and a Code.Block style. Set Language to `c`, `cpp`, `js`, `ts`, `python`, `rust`, `go`, `json`, `shell`, `sql` or `text`.
A language or title adds a header. Set NoHeader to hide it.
Click the copy button to copy all lines. The button uses native focus and activation.
The listing sends no message. Scroll sideways to read long lines.

LineNumbers defaults to false. HighlightFrom and HighlightTo use one-based line numbers.
Use zero for both to omit emphasis. Set only HighlightFrom to emphasize one line.
The last line must be at least the first. Points defaults to 13 and MaxHeight defaults to no limit.
Pass zero to use either default. Negative settings are invalid.

[Source](../../../../../../src/fpas/std/ui/gui/code/widgets.fpas)
