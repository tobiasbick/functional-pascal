# Compiler and runtime architecture

Start with the [native compiler](../pascal/program-structure/native-compiler.md).
Use the [source map](../pascal/program-structure/compiler-source.md) to find the files for a change.

## Follow a program through the compiler

| Question | Reference |
| --- | --- |
| What does the bootstrap compiler implement? | [C11 compiler](../pascal/program-structure/bootstrap-source.md) |
| What can the compiler emit? | [Intermediate representation](../pascal/program-structure/compiler-ir.md) |
| How does the backend write machine code? | [Backend](../pascal/program-structure/native-backend.md), [target formats](../pascal/program-structure/native-targets.md) |
| Where do values live? | [Frames and objects](../pascal/program-structure/native-layout.md), [globals](../pascal/program-structure/native-globals.md), [heap](../pascal/program-structure/native-heap.md) |
| How do generated calls reach the runtime? | [Runtime ABI](../pascal/program-structure/runtime-abi.md), [bindings](../pascal/program-structure/runtime-bindings.md), [support](../pascal/program-structure/runtime-support.md) |

## Inspect native services

- [Execution](../pascal/program-structure/native-execution.md) and [numeric operations](../pascal/program-structure/native-numerics.md)
- [Process](../pascal/program-structure/native-process.md) and [child processes](../pascal/program-structure/native-child-processes.md)
- [TCP](../pascal/program-structure/native-tcp.md) and [TLS](../pascal/program-structure/native-tls.md)
- [Debugger](../pascal/program-structure/native-debugger.md) and [profiler](../pascal/program-structure/native-profiling.md)

[Build and distribution](../build/README.md) · [Documentation](../README.md)
