/* [Documentation](../../docs/pascal/program-structure/build/bootstrap-source.md#entry-and-state) */

#include "compiler.h"

#include <stdarg.h>
#include <stdio.h>

void source_coordinates(Position pos, size_t *line, size_t *column)
{
    *line = 1;
    *column = 1;
    for (size_t i = 0; i < pos.offset && i < pos.unit->length; ++i) {
        uint8_t byte = pos.unit->source[i];
        if (byte == '\r' || byte == '\n') {
            if (byte == '\r' || i == 0 || pos.unit->source[i - 1] != '\r')
                ++*line;
            *column = 1;
        } else {
            ++*column;
        }
    }
}

_Noreturn void fail(Compiler *c, Position pos, const char *format, ...)
{
    if (pos.unit) {
        size_t line, column;
        source_coordinates(pos, &line, &column);
        fprintf(stderr, "%s:%zu:%zu: ", pos.unit->path, line, column);
    }
    va_list args;
    va_start(args, format);
    vfprintf(stderr, format, args);
    va_end(args);
    fputc('\n', stderr);
    longjmp(c->error, 1);
}
