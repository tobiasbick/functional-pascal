// [Documentation](../../../docs/pascal/program-structure/build/build-source.md#third-party-builds)

// Keep the CUI core, software renderer, and inspection helpers in one translation unit.
#include "cui_core.c"
#include "inspection.c"

// Set button and inspector spacing without exposing the full theme layout.
CUI_API void fpas_cui_set_spacing(cui_ctx *ui, float factor) {
    if (ui) cui_theme_get(ui)->spacing = factor > 0 && isfinite(factor) ? factor : 1.0f;
}
