# Contributing to Functional Pascal

FPAS compiles itself and produces native executables for x86-64 Linux, FreeBSD, and Windows.
The production compiler, runtime and standard library use FPAS. A C11 toolchain compiles the [generated Stage 1 snapshot](docs/pascal/program-structure/build/snapshot.md).

## Choose a change

Bug fixes, clearer diagnostics, regression tests and smaller implementations are welcome.
Check the [handbook](docs/pascal/README.md) for implemented behavior and the
[grammar](docs/specs/grammar.ebnf) for syntax. See [open gaps](docs/future/README.md) for planned work.
Get explicit approval before changing FPAS syntax or adding a third-party DLL.

## Build and test

Install a C11 toolchain. Use MSVC on Windows.
Check the [bootstrap prerequisites](docs/pascal/program-structure/build/bootstrap.md) for Linux, FreeBSD, and WSL.
On WSL, choose any checkout directory on the distribution's Linux filesystem.

Run `./bootstrap.sh` on Linux, FreeBSD, or WSL, or `.\bootstrap.ps1` on Windows, from the checkout root.
Add `bin/` to your `PATH`. Use the [SDK commands](docs/pascal/program-structure/build/sdk-driver.md) for subsequent edits.

| Task | Command | Native tools |
| --- | --- | --- |
| Update the SDK | `fpas sdk build` | None |
| Test affected code | `fpas sdk test` | For native checks and tests that call these tools |
| Check the workspace and run all tests | `fpas sdk test --all` | A C11 toolchain and the [archive tools](docs/pascal/program-structure/build/distribution.md#release-archives) |

The first test run establishes a baseline with the full suite.
The build writes to `.bootstrap/` and publishes the SDK to `bin/`.
Edit the sources under `src/`. See the [compiler source map](docs/pascal/program-structure/build/compiler-source.md).

## Prepare a pull request

- Keep each change focused. Use English for code, comments, documentation and commit messages.
- Add a regression test for each fix. Put Stage 1 and C support tests in `tests/bootstrap/`,
  compiler and library tests in `tests/fpas/`, and native integration tests in `tests/native/`.
- Format changed FPAS files with `fpas fmt`. Verify them with `fpas fmt --check`.
- Update the handbook when behavior changes. Run the [documentation tests](docs/pascal/program-structure/build/documentation-examples.md)
  when you edit handbook examples. For prose changes, check links and run `git diff --check`.
- Before committing, [review all staged files](AGENTS.md#before-every-commit) for secrets, personal data and machine-specific details.
- Describe the problem, the resulting behavior and the checks you ran.

## Yes, your LLM may commit here

AI-assisted contributions are welcome. Agents must read [AGENTS.md](AGENTS.md) and follow the user's instructions for commits, pushes and merges.
If you use an agent, review the diff, verify the results and take responsibility for the change.
