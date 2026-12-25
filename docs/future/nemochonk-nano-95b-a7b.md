# FPAS agent-friendly tooling review from NemoChonk-Nano-95B-A7B

These proposals need project owner approval before implementation.

## Language

- Preserve the functional-first Pascal language and selected Ada conventions.
- Do not add Delphi or Free Pascal compatibility syntax.
- Do not add aliases or a second shorthand syntax for existing constructs.
- Keep explicit types, pattern matching, contracts, and named construct closers.

## CLI and documentation

- Add a short `fpas doc start` guide for agents.
- Keep the full reference in `fpas doc language`.
- Use layered help with examples for each subcommand.
- Keep the complete command catalog in `fpas schema --json`.
- Define stable JSON reports, stream usage, and exit codes.
- Publish versioned JSON schemas for reports, project manifests, workspaces, and edit plans.
- Support `--dry-run --json` and an explicit apply step for every write operation.
- Make repeated write operations safe.
- Add `fpas doctor --json` to validate SDK paths and report repair commands.

## Remove or reduce

- Remove redundant command aliases and options.
- Avoid interactive prompts for missing required arguments.
- Avoid implicit writes, decorative output on stdout, and ambiguous exit codes.
- Keep progress and diagnostics in their defined streams.

See the [agent reference](../pascal/agents/README.md) and the
[CLI and diagnostics guide](../pascal/program-structure/cli/cli.md) for the owning documentation.
