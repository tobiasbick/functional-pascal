# Program structure

Start with a single program. Move declarations into a unit when another program or test needs them.
A project selects units by namespace and declares its dependencies. A program project also names its entry file.
A workspace groups projects.

| Task | Guide |
| --- | --- |
| Declare a program, import units and control visibility | [Units and visibility](units.md) |
| Define project files, references and workspace members | [Projects and workspaces](projects.md) |
| Share one unit between a program and tests | [First project](../getting-started/first-project.md) |
| Check the executable format for your host | [Native targets](native-targets.md) |

## See also

- [Tools](../tools/README.md) for builds, checks, tests, debugging and profiling
- [Standard library](../std/README.md) for SDK units
- [Architecture](../../architecture/README.md) for compiler and runtime internals
- [Build and distribution](../../build/README.md) for compiler development
- [Pascal handbook](../README.md)
