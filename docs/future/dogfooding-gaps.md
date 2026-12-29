# FPAS dogfooding gaps

Record FPAS gaps here when application or test code needs a workaround.

## WebAssembly host tests

FPAS has no embedded WebAssembly engine or WASI import hooks.
Use an external engine to run the [command fixtures](../pascal/program-structure/compiler/wasi.md).
Use JavaScript with the engine API to replace individual imports and observe descriptor cleanup.

## Browser host

FPAS has no DOM, Canvas 2D or browser automation bindings.
Use the [JavaScript host and browser tests](../pascal/program-structure/compiler/web.md) to deliver events and verify rendered pixels.
Use a separate C caller for an independent check of the wasm32 C calling convention.
