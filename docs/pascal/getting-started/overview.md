# Overview

Functional Pascal (FPAS) uses Pascal blocks, named closers, and explicit types.
Start with [Hello world](hello-world.md) to build your first native program.

## Core properties

- **Self-hosted compiler** — The [compiler entry point](../../../src/fpas/compiler/fpas.fpas) is written in FPAS.
  The [bootstrap](../program-structure/build/bootstrap.md) builds it from source.
- **Native executable** — The compiler writes ELF on Linux and PE32+ on Windows.
  The embedded runtime checks arithmetic and tracks ownership. It schedules
  dependency graphs and task batches. [Native targets](../program-structure/projects/native-targets.md)
- **Values** — Changing a writable binding preserves earlier copies of a non-owning value.
  Pass a [`var` argument](../language/functions/var-parameters.md) to give a routine exclusive write access.
- **Resources** — A [`using const` binding](../language/error-handling/resources.md) owns a resource.
  Resources release in reverse acquisition order when control leaves their scope.
- **Explicit types** — Every binding, parameter, routine result, and record
  field states its type.
- **Errors and absence** — Use [`result` and `option`](../language/error-handling/option-result.md) for expected failures and absent values.
  `panic` reports a runtime failure.
