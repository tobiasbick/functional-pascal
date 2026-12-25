# Discovery, parsing, and semantic verification

This plan covers `.fpasm` unit discovery, syntax representation, semantic checking, and unit-cache persistence.
Return to the [`.fpasm` overview](README.md) for architectural goals and phase ordering.

## Goal

Check every `.fpasm` rule inside `compiler-workspace`, `compiler-syntax`, and `compiler-semantic`.
`fpas check`, `fpas lint`, and `fpas build` must report identical diagnostics and share the persistent unit cache.
Lowering and the x86-64 backend never issue language or type diagnostics.

## Unit discovery

Update workspace indexing and loose-file resolution so `uses Math.Fast as Fast;` resolves either `math/fast.fpas` or `math/fast.fpasm`.

| File | Change |
| --- | --- |
| [src/bootstrap/frontend/unit.c](../../../src/bootstrap/frontend/unit.c) | If `.fpas` is absent and `.fpasm` exists, report that `.fpasm` units require the self-hosted FPAS compiler. |
| `Compiler.Workspace.Files` and `Compiler.Workspace.UnitIndex` | Index `.fpasm` files with `.fpas` files in `units` projects and the SDK `std/` tree. |
| [src/fpas/compiler/compiler/semantic/driver/sources.fpas](../../../src/fpas/compiler/compiler/semantic/driver/sources.fpas) | Resolve `.fpasm` unit paths in `LoosePath` and project discovery. Report a conflict if `name.fpas` and `name.fpasm` both exist. |

## Module layout

Group the new frontend units by concern in `compiler-syntax` and `compiler-semantic`:

| Unit | Responsibility |
| --- | --- |
| `Compiler.Syntax.Fpasm.Model` | Immutable syntax tables for routines, annotations, blocks, block parameters, instructions, and terminators with UTF-8 byte spans. |
| `Compiler.Syntax.Fpasm.Parser` | Preprocess `#if` directives with [directives.fpas](../../../src/fpas/compiler/compiler/source/directives.fpas). Parse the `unit` heading, signatures, annotations, and blocks. Recover at line and block boundaries. |
| `Compiler.Semantic.Fpasm.Signatures` | Register routine symbols and variant sets in `Model.UnitSemantics`. Reject unsupported boundary types. |
| `Compiler.Semantic.Fpasm.Catalog` | Describe every mnemonic: operand count, exact operand types, result type, mutability rule, checked or unchecked level, and required feature. |
| `Compiler.Semantic.Fpasm.Dominance` | Check block reachability, build the dominator tree, and verify single assignment and dominance of every `%reg` use. |
| `Compiler.Semantic.Fpasm.Verify` | Check block arguments, return types, literal ranges, `const` versus `mut` access, span permissions, and feature rules. |
| `Compiler.Semantic.Fpasm.Calls` | Check `.fpas` call sites of `.fpasm` routines: the static aliasing rule and the effect rules. |

## Semantic checks

Run these checks during `fpas check` and `fpas build`:

1. **Unit header:** The declared `unit` name matches the file path. The unit has no `uses` clauses and no type declarations.
2. **Boundary types:** Reject each parameter or return type outside the [boundary types](language.md#boundary-types). Reject `var` on non-array parameters.
3. **CFG integrity:** Require `block entry:` first with zero parameters. Reject duplicate block names, unreachable blocks, and missing terminators. Match every `jump` or `branch` argument list to the parameter types of its target block.
4. **SSA and dominance:** Reject duplicate `%reg` definitions, `%reg` names that shadow parameters, and each `%reg` read that its definition does not dominate.
5. **Exact operand types:** Check every instruction against `Compiler.Semantic.Fpasm.Catalog`. Reject implicit widening, narrowing, sign changes, and pointer-to-integer conversions. Reject literals outside the range of their slot type.
6. **Access permissions:** Reject `span.store` and `span.mut_ptr` on value array parameters. Reject `ptr.store*` and `atomic.*` writes on `ptr<const T>`. Require 32-bit or 64-bit integer element types for `atomic.*` pointers.
7. **Feature rules:**
   - A variant set has exactly one baseline routine. All routines in the set have identical signatures and the same visibility.
   - Reject each feature-gated type or mnemonic in a routine whose feature list does not contain the feature.
   - Reject `call` from a routine to a routine whose feature list is not a subset of the caller's list.
   - Reject unknown feature names in `@Target.Features`.
8. **Static aliasing:** At an `.fpas` call site, reject the same binding in a `var` array argument and another array argument.
9. **Effects:** Mark routines with `span.store`, `ptr.store*`, or `atomic.*` as impure. Reject calls to them in `requires` and `ensures` contracts of `.fpas` callers.

## Unit cache integration

- Serialize checked export signatures, variant sets with their feature lists, effect flags, and leaf-inline eligibility into the existing unit check cache.
- Warm `.fpas` builds reuse `.fpasm` interfaces without parsing unchanged `.fpasm` files.

## Tests

Every new semantic diagnostic needs matching `fpas check` and `fpas build` failure tests, a cached recheck test, and a passing execution test.

- **Positive checks:** Valid scalar, checked span, unchecked pointer, atomic, and feature-variant units pass cold and warm `fpas check`.
- **Negative checks:**
  - A `.fpas` and `.fpasm` file with the same unit name.
  - `string`, `array of string`, and `record` in a signature.
  - `span.store` and `span.mut_ptr` on a value array.
  - `ptr.store` to `ptr<const float32>`.
  - A `%reg` use that its definition does not dominate.
  - Mismatched block arguments and an out-of-range literal.
  - `v8f32` in a routine without `@Target.Features('avx2')`.
  - A variant set without a baseline routine, with two baseline routines, and with different signatures.
  - A `call` from a baseline routine to an `avx2` routine.
  - The same binding passed to a `var` array parameter and a value array parameter.
  - A call to an impure `.fpasm` routine in a `requires` contract.
