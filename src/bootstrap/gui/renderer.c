// [Documentation](../../../docs/pascal/std/ui/gui/renderers.md)

// Return the platform renderer compiled into this SDK, or an empty name.
CUI_API const char *fpas_cui_gpu(void) {
#if CUI__APP_GPU
    return CUI__APP_GPU_NAME;
#else
    return "";
#endif
}

// Identify the renderer that owns the window after CUI has resolved fallbacks.
// Return AUTO only for a missing or uninitialized window.
CUI_API cui_renderer_kind fpas_cui_renderer(const cui_app *window) {
    if (window) {
        if (window->gpu) return CUI_RENDERER_GPU;
        if (window->gl) return CUI_RENDERER_OPENGL;
        if (window->sw) return CUI_RENDERER_SOFTWARE;
    }
    return CUI_RENDERER_AUTO;
}
