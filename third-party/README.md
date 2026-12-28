# Third-party components

## SDK

FPAS vendors the CUI user interface library. Its [snapshot record](cui/UPSTREAM.md)
identifies the upstream commit, source hashes and notices for the bundled components.

The compiler build puts `cui.dll` on Windows or `libcui.so` on Linux beside the
compiler. Each build copies the CUI notices to `bin/LICENSE/` and the
[FPAS license](../LICENSE.md) to `bin/LICENSE.md`.
The [release archives](../docs/pascal/program-structure/build/distribution.md#release-archives) include both.

The standard library bundles tables generated from the Unicode 17.0.0
character database. The SDK ships the [Unicode license](cui/LICENSE-Unicode.txt)
in the same notice directory.
[Unicode data and regeneration](../docs/pascal/std/text/unicode.md#regenerate-the-tables)
