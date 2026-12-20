# Ai

Compose a message and inspect an answer.

![AI conversation](../images/ai.png)

## Example

[View context](../README.md#example-context) · [Conversation controls](../ai.md)

```pascal fragment=gui-view
  const Sample: View := View.Ai(
    AI.Scene(
      Id := 'composer',
      Content := AI.Item.ChatComposer(AI.Composer(Draft := '', Placeholder := 'Ask a follow up'))
    )
  );
```

## Interaction and focus

Focus the composer and type a message. Press Enter to send or Shift+Enter to add a line.
Select a suggestion to receive its index. Expand a tool call to read its input and output.
Hover over a citation to preview the source. Use the response buttons to vote.

[Source](../../../../../../src/fpas/std/ui/gui/ai/widgets.fpas)
