# Document navigation

Give a [ScrollArea](widgets/scrollarea.md) a stable ID and a fixed height.
Place a [TocAnchor](widgets/tocanchor.md) before each heading.
Give [Toc](widgets/toc.md) the same scroll ID. Put the contents outside the scroll area.
Keep both views in the same scope. Use separate scopes for independent documents.

Create one `Nav.TocItem` per heading in document order.
Set `Title` to the link text and `Anchor` to the marker ID.
Each level adds 12 points of indentation. Use levels 0 through 4.
Use 1 through 64 entries with unique anchors.

CUI reads the previous frame positions. It selects the last heading that passed
the top 30 percent of the viewport. At the bottom it selects the final entry.
Store the zero-based index from the change message in the model.
Pass it back as `Active` to suppress repeated messages. Changing this value alone
does not scroll the document. CUI handles the jump when you activate a link.

[Renderer](../../../../../src/fpas/std/ui/gui/navigation/reader.fpas) ·
[Native checks](../../../../../tests/native/gui/readerchecks.fpas)
