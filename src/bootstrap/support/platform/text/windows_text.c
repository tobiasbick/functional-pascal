/* [Documentation](../../../../../docs/pascal/program-structure/runtime/runtime-support.md) */

#include "platform/text/windows_text.h"

#include <limits.h>
#include <stdlib.h>
#include <string.h>
#include <windows.h>

wchar_t *fpas_win_wide_text(FpasHostBytes text)
{
    if (text.data == NULL || text.length == 0 || text.length > INT_MAX ||
        memchr(text.data, 0, text.length) != NULL) {
        return NULL;
    }
    int count = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, (const char *)text.data, (int)text.length, NULL, 0);
    if (count <= 0 || (size_t)count >= SIZE_MAX / sizeof(wchar_t)) {
        return NULL;
    }
    wchar_t *wide = malloc(((size_t)count + 1) * sizeof(*wide));
    if (wide != NULL) {
        if (MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, (const char *)text.data, (int)text.length,
                                wide, count) != count) {
            free(wide);
            return NULL;
        }
        wide[count] = L'\0';
    }
    return wide;
}

char *fpas_win_utf8_text(const wchar_t *text)
{
    int count = WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, text, -1, NULL, 0, NULL, NULL);
    if (count <= 0) {
        return NULL;
    }
    char *utf8 = malloc((size_t)count);
    if (utf8 != NULL &&
        WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, text, -1, utf8, count, NULL, NULL) != count) {
        free(utf8);
        return NULL;
    }
    return utf8;
}
