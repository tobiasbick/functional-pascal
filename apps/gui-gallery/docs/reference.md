# Direct CUI comparison

[Pixel test](../README.md#pixel-test) · [Reference project](../tests/reference.fpasproj)

Build the project from the application directory with `fpas build tests/reference.fpasproj`.
The [frame driver](../tests/reference/fixed.fpas) replays the same input for two renderers.
One draws through the CUI calls below. The other passes the public view to
`Std.Test.Gui.Session.Paint` and applies the returned messages.
Keep the declarations in sync with the CUI snapshot specified in the [acceptance criteria](../README.md#cui-acceptance-criteria).

The trace viewer uses the same fixed UTC origin in the direct CUI call and the public view.
The flame graph uses the same origin in the reviewed Linux frame. Neither ruler depends on the system time zone.

## Bindings and data conversion

- [actions/native.fpas](../tests/reference/actions/native.fpas)
- [ai/native.fpas](../tests/reference/ai/native.fpas)
- [audio/native.fpas](../tests/reference/audio/native.fpas)
- [canvas/bars/native.fpas](../tests/reference/canvas/bars/native.fpas)
- [canvas/native.fpas](../tests/reference/canvas/native.fpas)
- [capture/native.fpas](../tests/reference/capture/native.fpas)
- [charts/native.fpas](../tests/reference/charts/native.fpas)
- [charts/visualization/native.fpas](../tests/reference/charts/visualization/native.fpas)
- [creative/native.fpas](../tests/reference/creative/native.fpas)
- [data/native.fpas](../tests/reference/data/native.fpas)
- [developer/api.fpas](../tests/reference/developer/api.fpas)
- [developer/inspection/api.fpas](../tests/reference/developer/inspection/api.fpas)
- [developer/inspection/native.fpas](../tests/reference/developer/inspection/native.fpas)
- [developer/inspection/rows.fpas](../tests/reference/developer/inspection/rows.fpas)
- [developer/native.fpas](../tests/reference/developer/native.fpas)
- [developer/rows.fpas](../tests/reference/developer/rows.fpas)
- [disclosure/native.fpas](../tests/reference/disclosure/native.fpas)
- [feedback/native.fpas](../tests/reference/feedback/native.fpas)
- [files/native.fpas](../tests/reference/files/native.fpas)
- [grid/native.fpas](../tests/reference/grid/native.fpas)
- [host/cui.fpas](../tests/reference/host/cui.fpas)
- [host/editors.fpas](../tests/reference/host/editors.fpas)
- [inputs/native.fpas](../tests/reference/inputs/native.fpas)
- [instruments/native.fpas](../tests/reference/instruments/native.fpas)
- [layout/native.fpas](../tests/reference/layout/native.fpas)
- [motion/native.fpas](../tests/reference/motion/native.fpas)
- [navigation/native.fpas](../tests/reference/navigation/native.fpas)
- [pickers/native.fpas](../tests/reference/pickers/native.fpas)
- [planning/native.fpas](../tests/reference/planning/native.fpas)
- [selection/native.fpas](../tests/reference/selection/native.fpas)
- [social/native.fpas](../tests/reference/social/native.fpas)
