# Program structure

Start with a single program. Move declarations into a unit when another program or test needs them.
A project selects units by namespace and declares its dependencies. A program project also names its entry program.
A workspace groups projects.

| Task | Guide |
| --- | --- |
| Declare a program, import units and control visibility | [Units and visibility](projects/units.md) |
| Define project files, references and workspace members | [Projects and workspaces](projects/projects.md) |
| Share one unit between a program and tests | [First project](../getting-started/first-project.md) |
| Check the executable format for your host | [Native targets](projects/native-targets.md) |

## Subdirectories

| Directory | Contents |
| --- | --- |
| `projects/` | Units, projects, workspaces, and supported targets |
| `cli/` | CLI commands, diagnostics, caches, queries, formatting, linting, debugging, profiling, tests, and benchmarks |
| `build/` | Bootstrap, CUI build, distribution, compiler source maps, unit formats, and runtime archive |
| `compiler/` | Native compiler architecture, SSA IR, backend, layout, ownership, heap, and vectorization |
| `runtime/` | Runtime ABI, bindings, support services, processes, execution, TCP, and TLS |

## See also

- [Tools](../tools/README.md) for builds, checks, tests, debugging and profiling
- [Standard library](../std/README.md) for SDK units
- [Architecture](../../architecture/README.md) for compiler and runtime internals
- [Build and distribution](../../build/README.md) for compiler development
- [Pascal handbook](../README.md)
