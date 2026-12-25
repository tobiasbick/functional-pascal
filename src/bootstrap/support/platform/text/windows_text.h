/* [Documentation](../../../../../docs/pascal/program-structure/runtime/runtime-support.md) */

#ifndef FPAS_PLATFORM_WINDOWS_TEXT_H
#define FPAS_PLATFORM_WINDOWS_TEXT_H

#include "host/session.h"

#include <wchar.h>

/* Return an owned NUL-terminated UTF-16 copy of nonempty UTF-8 text without
   embedded NUL. Return NULL on invalid input or allocation failure. */
wchar_t *fpas_win_wide_text(FpasHostBytes text);
/* Return an owned UTF-8 copy of NUL-terminated UTF-16 text, or NULL on
   conversion or allocation failure. Free the result after use. */
char *fpas_win_utf8_text(const wchar_t *text);

#endif
