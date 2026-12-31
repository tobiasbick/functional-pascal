# Bootstrap performance and code size

The [C11 snapshot](../pascal/program-structure/build/snapshot.md) builds the full Stage 1 CLI with its own runtime.
The [clean bootstrap budget](build-performance.md#command-budgets) is 120 seconds per host.
Measure the build from empty outputs separately from an [ordinary SDK edit](../pascal/program-structure/build/sdk-driver.md).

## Measure a clean build

1. Use isolated checkouts without `bin/` or `.bootstrap/` on native Windows and the Linux filesystem in WSL. Record the revision, toolchain, job count and machine load.
2. Run the [bootstrap script](../pascal/program-structure/build/bootstrap.md) three times per platform from empty outputs. Record wall time and peak memory. Report medians and ranges.
3. Time C compilation, runtime generation, the native compiler build, standard library and SDK publication separately. Record the sizes of Stage 1, the runtime archive and the native compiler. Count generated C separately from maintained code.
4. Use [the release checks](../pascal/program-structure/build/distribution.md#verification) to verify the runtime and compiler byte for byte. Regenerate the C files and compare them with the input snapshot.
5. Check the [array workloads](../pascal/program-structure/build/bootstrap-arrays.md) and the [wire benchmark](../pascal/program-structure/cli/benchmarks.md#workloads) before changing buffer ownership or serialization.

## Open work

- Compare the number of translation units and the C optimization level against total build time and peak memory. Include the time Stage 1 spends compiling FPAS.
- Measure how much time [Stage 1](../pascal/program-structure/build/sdk-driver.md#bootstrap) spends on checks, SSA optimization and code generation. Use a separate diagnostic run for allocation counts.
- Compare generated size and compile time before changing the [C11 generator](../pascal/program-structure/build/snapshot.md#generator). Preserve the single-translation-unit build and source-level diagnostics.
