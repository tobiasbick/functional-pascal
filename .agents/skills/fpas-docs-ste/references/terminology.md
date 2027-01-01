# STE terminology and avoid-list

Companion reference for [fpas-docs-ste](../SKILL.md). Use one canonical term
for each concept across all Markdown files.

## Words and phrases to avoid

Replace vague, wordy, or ambiguous wording with direct alternatives.

| Avoid | Use instead | Reason |
| --- | --- | --- |
| `simply`, `just`, `easily`, `basically`, `actually`, `obviously` | Omit | Filler words add noise and dismiss difficulty. |
| `please note that`, `note that`, `keep in mind that`, `it is important to` | State the rule directly | Front-load the actual rule. |
| `utilize`, `leverage`, `facilitate` | `use`, `enable`, or a specific verb | Prefer plain verbs. |
| `perform execution of`, `make a call to`, `do a check of` | `run`, `call`, `check` | Avoid nominalizations. |
| `in order to` | `to` | Shorter and clearer. |
| `prior to` / `subsequent to` | `before` / `after` | Plain prepositions. |
| `in the event that` / `provided that` | `if` | Direct condition. |
| `due to the fact that` / `as a result of` | `because` | Direct cause. |
| `via` | `with` or `through` | Clearer English preposition. |
| `a number of`, `various`, `several different` | Exact count or `several` | Be specific. |
| `is able to`, `has the ability to` | `can` | Direct modal verb. |
| `allows you to`, `enables you to` | `lets you` or imperative verb | Shorter and active. |
| `make sure` | `verify` or `ensure` | Clear technical verb. |
| `should` (in contracts or rules) | `must` or simple present tense | Avoid ambiguous obligation. |
| `currently`, `at this time`, `for now`, `previously`, `now` | Omit | Document current implemented behavior only. |
| `etc.`, `and so on` | Name the concrete items or state the category | Avoid open-ended ambiguity. |
| `thing`, `stuff`, `handler` (when vague) | Exact type, callback, or routine name | Name the actual construct. |

## FPAS language

See [FPAS for agents](../../../../docs/pascal/agents/README.md) for the
language summary and the [handbook](../../../../docs/pascal/README.md) for
full semantics.

| Canonical term | Avoid | Usage |
| --- | --- | --- |
| `program` | `script`, `entry file` | Executable source declared with `program Name; ... end program;`. |
| `unit` | `module`, `namespace` | Library source declared with `unit Name; ... end unit;`. |
| `routine` | `subroutine`, `callable` | General term covering `function` and `procedure`. |
| `binding` (`const`, `var`) | `local`, `let`, `immutable variable` | `const` cannot be reassigned. `var` can be reassigned. |
| `record` | `struct`, `class`, `object` | Nominal type with value semantics, declared with `record ... end record;`. |
| `enum` | `sum type`, `variant type`, `tagged union` | Type declared with `enum ... end enum;`, fieldless or with payloads. |
| `error` family | `exception type` | Type declared with `error ... end error;`. |
| `variant` | `tag`, `case label` | One member of an `enum` or `error` family, such as `Phase.Ready` or `Packet.Data(...)`. |
| `distinct` type | `newtype`, `strong typedef` | Nominal wrapper declared with `distinct`, for example `type UserId = distinct int64;`. The handbook groups aliases, `distinct` types, and subranges as domain types. |
| `subrange` | `range type` | Inclusive `int64` bounds, for example `type Percent = int64 range 0..100;`. |
| `contract` (`requires`, `ensures`) | `assertion`, `guard clause` | Precondition and successful-return postcondition at a program or library entry point. |
| `uses` alias | `import`, `using` | Explicit alias introduced by `uses Qualified.Name as Alias;`. |
| `discard` | `ignore`, `void cast` | `discard Call();` drops a function result. |
| `option of [T]` | `nullable`, `optional`, `maybe` | `Some(Value)` or `None`. |
| `result of [T, E]` | `Outcome`, `Either` | `Ok(Value)` or `Error(Err)`. |
| `try` | `propagate`, `question-mark operator` | Unwraps `Ok` or `Some`, or returns the `Error` or `None` from the enclosing function. |
| `panic` | `throw`, `crash` | `panic(Message)` aborts execution with a runtime diagnostic. |
| `using const` | `await using`, `auto-dispose` | Binds a scoped resource and releases it in reverse order. |

## Tasks

See [tasks](../../../../docs/pascal/std/execution/tasks.md).

| Canonical term | Avoid | Usage |
| --- | --- | --- |
| `task` | `future`, `promise` | A callable returning `result of [A, E]` that runs in a task scope or batch. |
| `expected error` | `typed error`, `soft error`, `Outcome.Failure` | `Error(E)` returned by `result of [A, E]`. |
| `runtime diagnostic` | `exception`, `crash` | Runtime failure, including a cleanup failure, reported separately from the task result. |
| `cancellation` | `cancellation token`, `abort signal` | Request that stops further admission and asks running siblings to finish cleanup. |

## Host operations

See the [native compiler guide](../../../../docs/pascal/program-structure/compiler/native-compiler.md).

| Canonical term | Avoid | Usage |
| --- | --- | --- |
| `host import` | `syscall`, `native binding` | Named operation in the host catalog, such as `fs.read` or `process.start`. |
| `host adapter` | `backend`, `runtime plugin` | Implementation that performs host imports for a session. |
| `IoError` | `IO exception`, `errno` | Error family returned by file and process imports. |
| `Child.Handle` | `Process`, `PID` | Owned handle for one child process tree. A detached launch returns a process ID. |

## Toolchain

| Canonical term | Avoid | Usage |
| --- | --- | --- |
| `fpas` | `compiler tool`, `dotnet` | Published compiler CLI. `fpas build` writes an executable. Start the executable directly. |
| `ELF` or `PE32+` | `package` | Native executable formats on Linux and Windows, respectively. |
| `.fpasproj` | `MSBuild project` | JSON project manifest of kind `units`, `program`, or `tests`. |
| `.workspace` | `solution`, `.slnx` | JSON workspace that lists project paths. |
| `SDK` | `NuGet package`, `Fpas.NET.Sdk` | Published native toolchain. The [bootstrap guide](../../../../docs/pascal/program-structure/build/bootstrap.md) lists its files, including `std/` and `runtime/`. |
| `pascal` fence | `fragment`, `snippet` | Markdown fence that contains FPAS accepted by this compiler. |

## Rewrite examples

**Verbose:**
> Please note that in order to simply make sure a failed read does not get
> ignored, you should utilize try so that the error is able to be propagated.

**STE:**
> `try` returns `Error(E)` from the enclosing function when the expression is
> `Error`. The function must return `result of [U, E]` with the same `E`.

**Verbose:**
> This command allows you to easily compile a script into a binary via the
> compiler tool.

**STE:**
> Run `bin/fpas build source.fpas ./output` on Linux to produce an ELF executable.
