// [Documentation](../../../docs/pascal/program-structure/build/build-source.md#third-party-builds)

// Keep the window and context internals private to this translation unit.
#include "cui.c"
#if defined(CUI_WAYLAND)
#include "cui_app.c"
#endif

#include "inspection.c"
#include "renderer.c"
#include "opengl.c"
