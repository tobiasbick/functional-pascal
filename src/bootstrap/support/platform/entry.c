/* [Documentation](../../../../docs/pascal/program-structure/runtime/runtime-support.md) */

#include "platform/entry.h"

#ifdef _WIN32
#include "platform/text/windows_text.h"

#include <errno.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

int fpas_bootstrap_windows_main(int argc, wchar_t **argv, FpasBootstrapCommand command)
{
    if (argc < 0 || (size_t)argc >= SIZE_MAX / sizeof(char *))
        return EXIT_FAILURE;
    char **arguments = calloc((size_t)argc + 1, sizeof(*arguments));
    if (arguments == NULL)
        return EXIT_FAILURE;
    int converted = 0;
    while (converted < argc) {
        arguments[converted] = fpas_win_utf8_text(argv[converted]);
        if (arguments[converted] == NULL)
            break;
        ++converted;
    }
    int status = EXIT_FAILURE;
    if (converted == argc)
        status = command(argc, arguments);
    else
        fputs("Cannot convert bootstrap command line to UTF-8\n", stderr);
    for (int i = 0; i < converted; ++i)
        free(arguments[i]);
    free(arguments);
    return status;
}

static wchar_t *wide(const char *text)
{
    wchar_t *converted = fpas_win_wide_text((FpasHostBytes){(const uint8_t *)text, strlen(text)});
    if (converted == NULL)
        errno = EINVAL;
    return converted;
}

FILE *fpas_bootstrap_open(const char *path, const char *mode)
{
    wchar_t *name = wide(path);
    if (name == NULL)
        return NULL;
    wchar_t *access = wide(mode);
    FILE *stream = access == NULL ? NULL : _wfopen(name, access);
    int code = errno;
    free(access);
    free(name);
    errno = code;
    return stream;
}

int fpas_bootstrap_remove(const char *path)
{
    wchar_t *name = wide(path);
    if (name == NULL)
        return -1;
    int result = _wremove(name);
    int code = errno;
    free(name);
    errno = code;
    return result;
}
#else
FILE *fpas_bootstrap_open(const char *path, const char *mode)
{
    return fopen(path, mode);
}

int fpas_bootstrap_remove(const char *path)
{
    return remove(path);
}
#endif
