# Functional Pascal

FPAS compiles Pascal programs to native executables for x86-64 Linux, FreeBSD, and Windows.
The compiler and standard library are written in FPAS. A C11 compiler builds Stage 1 from a [generated snapshot](docs/pascal/program-structure/build/snapshot.md).

> **⚠️ Disclaimer** — This is a small hobby project, entirely vibe-coded. I have no idea where it will end up.
>
> I started with a Rust bytecode VM. Builds took too long and used too much disk space.
> I switched to the CLR for the tooling and the NuGet ecosystem.
> In this third version, the same FPAS compiler generates its C11 snapshot and compiles itself to native code.
>
> I kept the Rust and CLR versions in backup branches. I like this version.

## Use a release archive

Choose `fpas-win-x64.zip` for Windows, `fpas-linux-x64.tar.gz` for Linux and WSL with glibc, or `fpas-freebsd-x64.tar.gz` for FreeBSD.
Extract the archive into an empty directory. Keep the compiler, libraries and guides together.
Add the directory containing `fpas.exe` or `fpas` to your `PATH`.
Run `fpas env` to check the target and SDK paths. Run `fpas doc --topics` for the offline guides.

## Build from source

Install a C11 toolchain.
On Windows, use MSVC. On Linux, FreeBSD, and WSL, install the [OpenSSL prerequisites](docs/pascal/program-structure/build/bootstrap.md).
CUI builds without window-system headers or GPU development libraries; see [CUI build](docs/pascal/program-structure/build/cui-build.md).
Run the command for your platform from the repository root.

| Platform | Build the SDK | Read the language guide |
| --- | --- | --- |
| Linux, FreeBSD, or WSL | `./bootstrap.sh` | `bin/fpas doc language` |
| Windows PowerShell | `.\bootstrap.ps1` | `.\bin\fpas.exe doc language` |

After the build, add the repository's `bin/` directory to your `PATH`.
Run [`fpas sdk build`](docs/pascal/program-structure/build/sdk-driver.md) from the checkout root to update the SDK after an edit.

See [Contributing](CONTRIBUTING.md) to work on FPAS or [Distribution](docs/pascal/program-structure/build/distribution.md) to build a release archive.

## Write a program

With `fpas` on your `PATH`, run these commands in a directory where `Hello` does not yet exist.

```sh
fpas init project Hello
fpas run Hello/Hello.fpasproj
```

The command creates `Hello/Hello.fpasproj` and `Hello/main.fpas`.
The program prints `Hello from FPAS`.
To build a standalone executable from a single source file, follow [Hello world](docs/pascal/getting-started/hello-world.md).

## Use a coding agent

Use the [FPAS skill](.agents/skills/fpas/SKILL.md) for programs, libraries and tests.
Use the [FPASM skill](.agents/skills/fpasm/SKILL.md) for typed kernels and their FPAS callers.
To use either skill in another project, copy its folder into that project's `.agents/skills/` directory.
Each skill works independently with the installed SDK. Run `fpas doc --topics` for the offline guides.

## Find a guide

| Task | Start here |
| --- | --- |
| Learn the language | [Handbook](docs/pascal/README.md) · [Examples by task](docs/pascal/examples/README.md) |
| Run examples and applications | [Standard library examples](examples/std/README.md) · [Applications](apps/README.md) |
| Draw a desktop window | [Window renderers](docs/pascal/std/ui/gui/renderers.md) · [Desktop host](docs/pascal/std/ui/gui/host.md) |
| Find a library routine | [Standard library](docs/pascal/std/README.md) · [Offline lookup](docs/pascal/program-structure/cli/api-lookup.md) |
| Write FPAS with an agent | [Agent reference](docs/pascal/agents/README.md) |
| Work on the compiler | [Architecture](docs/architecture/README.md) · [Tests](docs/pascal/program-structure/build/compiler-tests.md) |
| Check platform support | [Targets](docs/pascal/program-structure/projects/native-targets.md) · [Limits](docs/limits.md) |

[Documentation index](docs/README.md) · [BSD 3-Clause license](LICENSE.md) · [Third-party notices](third-party/README.md)
