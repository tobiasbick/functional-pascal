// [Documentation](../../docs/pascal/program-structure/compiler/web.md)

// Keep access to frame-local structures in the same translation unit as the
// pinned CUI core. No browser code needs offsets into the private context.
#include "cui_core.c"
#include "widgets/grid.h"
#include "widgets/semantics.h"
#include "widgets/desktop.h"
#include "widgets/planning.h"
#include "widgets/storage.h"
#include "widgets/board.h"
#include "widgets/emoji.h"
#include "widgets/actions.h"
#include "widgets/signature.h"
#include "widgets/details.h"
