# Agent-friendly tooling review proposals

These consolidated proposals need project owner approval before implementation.

## Language

- Preserve the functional-first Pascal language and selected Ada conventions.
- Do not add Delphi or Free Pascal compatibility syntax, aliases or a second shorthand syntax.
- Keep explicit types, pattern matching, contracts and named construct closers.
- Decide whether to keep rejecting extension methods (record methods and explicit `uses` aliases already cover the same calls).
- Prefer diagnostic fixes and `query complete` over new syntax to help agents write correct code.

## CLI and documentation

- Add a short `fpas doc start` guide for agents. Keep the full reference in `fpas doc language`.
- Keep the complete command catalog in `fpas schema --json`. Add per-command `exitCodes`, `writes`, `supportsJson` and `supportsDryRun` fields.
- Record the `fmt --check` exit status `3` in the schema.
- Publish versioned JSON schemas for reports, project manifests, workspaces and edit plans from one source.
- Support `--dry-run --json` and an explicit apply step for every write operation. Review `fmt`, which writes in place by default.
- Make repeated write operations safe.
- Add read-only `fpas doctor --json` to validate SDK paths and report exact repair commands.

## Standard library

- Consider adding a named ESC constant to [terminal output](../pascal/std/console.md) instead of `#27`.

## Toolchain

- Defer a registry, version resolution and `fpas add`. Keep local path references for [projects](../pascal/program-structure/projects/projects.md).
- If `fpas add` is added later, limit the first version to local paths with content hashes in a lockfile, `--dry-run --json` and no network by default.

## Remove or reduce

- Remove redundant command aliases and options after an audit.
- Avoid interactive prompts for missing required arguments, implicit writes, decorative stdout output and ambiguous exit codes.
- Keep progress and diagnostics in their defined streams.

See the [agent reference](../pascal/agents/README.md) and the
[CLI and diagnostics guide](../pascal/program-structure/cli/cli.md) for the owning documentation.
