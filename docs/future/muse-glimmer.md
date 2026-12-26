# FPAS agent-friendly tooling review from Muse Glimmer

These proposals need project owner approval before implementation.

## Language

- Preserve the functional-first Pascal language and selected Ada conventions.
- Do not add extension methods. Record instance and static methods and free
  routines with explicit `uses` aliases already cover the same calls.
- Do not add Delphi or Free Pascal compatibility syntax.
- Do not add aliases or a second shorthand syntax for existing constructs.
- Keep explicit types, pattern matching, contracts, and named construct closers.
- Prefer diagnostic fixes and `query complete` over new syntax to help agents
  write correct code.

## CLI and documentation

- Add a short `fpas doc start` guide for agents. Keep the full reference in
  `fpas doc language`.
- Keep layered help with examples for each subcommand.
- Keep the complete command catalog in `fpas schema --json`. Add per-command
  `exitCodes`, `writes`, `supportsJson`, and `supportsDryRun` fields.
- Define stable JSON reports, stream usage, and exit codes. Record the
  `fmt --check` exit status `3` in the schema.
- Publish versioned JSON schemas for reports, project manifests, workspaces,
  and edit plans. Generate them from one source.
- Support `--dry-run --json` and an explicit apply step for every write
  operation. Review `fmt`, which writes in place by default.
- Make repeated write operations safe.
- Add `fpas doctor --json` to validate SDK paths. Report exact repair
  commands. Keep `doctor` read-only.

## Standard library

- Add a named ESC constant to [terminal output](../pascal/std/console.md).
  Use it in `Std.Console` and examples instead of `#27`.

## Toolchain

- Defer a registry, version resolution, and `fpas add`. Keep local path
  references for [projects](../pascal/program-structure/projects/projects.md).
- If `fpas add` is added later, limit the first version to local paths.
  Record content hashes in a lockfile. Support `--dry-run --json`. Use no
  network by default.

## Remove or reduce

- Remove redundant command aliases and options after an audit.
- Avoid interactive prompts for missing required arguments.
- Avoid implicit writes, decorative output on stdout, and ambiguous exit codes.
- Keep progress and diagnostics in their defined streams.

See the [agent reference](../pascal/agents/README.md) and the
[CLI and diagnostics guide](../pascal/program-structure/cli/cli.md) for the owning documentation.
