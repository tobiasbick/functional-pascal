# AI conversation controls

Import `Std.Ui.Gui.Ai` as `AI`. Pass an `AI.Scene` to [Ai](widgets/ai.md).
Give each scene a stable local ID. Set `Content` to one of the items below.
Use `Changed` to convert events to application messages. Live resize suppresses messages.

## Conversation

| Item | Input and result |
| --- | --- |
| Reasoning | Put the explanation in `Children`. Set `Thinking` while a task runs. CUI opens and folds the explanation until the user sets its state. |
| ToolCall | Supply the name, status and elapsed seconds. Supply input or output text to let the user expand the call. |
| AgentStatus | Show the task name, status and elapsed seconds. A running task reports the frame duration in `Tick`. |
| AgentPlan | Supply a title and at least one step. Read the zero-based step index from `Select`. |
| Citation | Supply a positive citation number and one source. A click reports the citation number in `Select`. |
| SourceList | Supply at least one source. A click reports its zero-based index in `Select`. |
| ContextMeter | Supply usage, a positive limit and optional chart items for the breakdown. |
| ResponseActions | Set the vote to −1, 0 or 1. Read the updated vote and button flags from `React`. An empty copy string hides Copy. |
| PromptSuggestions | Supply at least one suggestion. Use zero for the default column count. Read the zero-based index from `Select`. |
| ChatComposer | Supply the current draft and model selection. Read the edited values and actions from `Compose`. |

Only Reasoning accepts children. Use finite, nonnegative times.
Combine [chat bubbles](social.md) with the [typewriter](motion.md) for a conversation.

## Composer

Set `Capacity` in UTF-8 bytes including the final zero. Use zero for a buffer that can grow.
Set `Selected` to a valid zero-based model index or zero for an empty list.
Copy the draft and selection from the event to the model. Remove the attachment at `Removed` if the index is nonnegative.
Use `AttachNotice` for feedback when the user requests a file.

Press Enter to send. Press Shift+Enter to insert a line break.
Set `Busy` to show Stop. The application decides when to clear the draft and end the task.
To show the recorder, supply the recording state, elapsed time and levels from zero to one.
The application handles audio, file access and any network requests.

[Types](../../../../../src/fpas/std/ui/gui/ai.fpas) ·
[Renderer](../../../../../src/fpas/std/ui/gui/ai/widgets.fpas) ·
[Composer](../../../../../src/fpas/std/ui/gui/ai/composer.fpas) ·
[CUI imports](../../../../../src/fpas/std/ui/gui/ai/native.fpas) ·
[Behavior tests](../../../../../tests/native/gui/aichecks.fpas)
