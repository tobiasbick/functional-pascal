# Compiler and runtime architecture

Start with the [native compiler](../pascal/program-structure/compiler/native-compiler.md).
Use the [source map](../pascal/program-structure/build/compiler-source.md) to find the files for a change.

## Follow a program through the compiler

| Question | Reference |
| --- | --- |
| What does the bootstrap compiler implement? | [C11 compiler](../pascal/program-structure/build/bootstrap-source.md) |
| What can the compiler emit? | [Intermediate representation](../pascal/program-structure/compiler/compiler-ir.md) |
| How does the backend write machine code? | [Backend](../pascal/program-structure/compiler/native-backend.md), [target formats](../pascal/program-structure/projects/native-targets.md) |
| Where do values live? | [Frames and objects](../pascal/program-structure/compiler/native-layout.md), [globals](../pascal/program-structure/compiler/native-globals.md), [heap](../pascal/program-structure/compiler/native-heap.md) |
| How do generated calls reach the runtime? | [Runtime ABI](../pascal/program-structure/runtime/runtime-abi.md), [bindings](../pascal/program-structure/runtime/runtime-bindings.md), [support](../pascal/program-structure/runtime/runtime-support.md) |

## Inspect native services

- [Execution](../pascal/program-structure/runtime/native-execution.md) and [numeric operations](../pascal/program-structure/compiler/native-numerics.md)
- [Process](../pascal/program-structure/runtime/native-process.md) and [child processes](../pascal/program-structure/runtime/native-child-processes.md)
- [TCP](../pascal/program-structure/runtime/native-tcp.md) and [TLS](../pascal/program-structure/runtime/native-tls.md)
- [Debugger](../pascal/program-structure/compiler/native-debugger.md) and [profiler](../pascal/program-structure/compiler/native-profiling.md)

[Build and distribution](../build/README.md) · [Documentation](../README.md)
