# `Std.Ui.Mvu.Composition`

Use `uses Std.Ui.Mvu.Composition as Composition;` when a parent update
delegates to a child update in an [MVU session](../mvu.md#drive-a-session).

`MapCommand(Value, Messages, Requests, Scope)` translates one child command.
Supply a mapping from child messages to parent messages. Supply another
mapping for custom host requests. The host runs mapped work when it executes
the command. Streaming progress and optional final messages both pass through
`Messages`. A close request keeps its original meaning.

`MapTransition(Value, Messages, Requests, Scope)` keeps the child's next
model and translates each command in order. Store the returned child model
in the parent model.

`MapSubscriptions(Sources, Messages, Scope)` translates each selected child
source. Its progress and final messages go through the same message mapping
as child commands.

A nonempty scope qualifies start, cancel, subscription, and focus IDs as
`Scope + '/' + Id`. An empty scope keeps IDs at the root of that mapping.
`ScopeId(Scope, Id)` applies the same rule to a local, nonempty ID. Give
independent children distinct paths. Pass the same scope to desktop
[`MapView`](../gui/views.md) to align focus requests with controls.

[Source](../../../../../src/fpas/std/ui/mvu/composition.fpas) ·
[Command and transition tests](../../../../../tests/fpas/std/ui/mvu/composition.fpas)
