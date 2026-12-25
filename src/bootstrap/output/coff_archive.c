/* [Documentation](../../../docs/pascal/program-structure/build/bootstrap-source.md#output-and-storage) */

#include "codegen/pe/coff.h"
#include "platform/entry.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static bool read_file(const char *path, FpnObjectBytes *bytes)
{
    FILE *input = fpas_bootstrap_open(path, "rb");
    if (!input)
        return false;
    long length = fseek(input, 0, SEEK_END) == 0 ? ftell(input) : -1;
    if (length <= 0 || length > FPN_LIMIT || fseek(input, 0, SEEK_SET) != 0) {
        fclose(input);
        return false;
    }
    uint8_t *copy = malloc((size_t)length);
    bool ok = copy && fread(copy, 1, (size_t)length, input) == (size_t)length;
    if (fclose(input) != 0)
        ok = false;
    if (ok)
        *bytes = (FpnObjectBytes){copy, (size_t)length};
    else
        free(copy);
    return ok;
}

static void set_u32(uint8_t *target, uint32_t value)
{
    memcpy(target, &value, sizeof(value));
}

static bool copy_range(uint8_t *out, size_t *position, FpnObjectBytes input, size_t from, size_t count)
{
    if (from > input.length || count > input.length - from ||
        *position > input.length || count > input.length - *position)
        return false;
    memcpy(out + *position, input.bytes + from, count);
    *position += count;
    return true;
}

static bool copy_section(uint8_t *out, size_t *position, const FpnCoffObject *object, size_t index)
{
    uint8_t *header = out + COFF_HEADER + index * COFF_SECTION;
    const FpnCoffSection *section = &object->sections[index];
    if (section->group == COFF_IGNORE) {
        memset(header, 0, COFF_SECTION);
        return true;
    }
    set_u32(header + 28, 0);
    memset(header + 34, 0, 2);
    if (section->body) {
        set_u32(header + 20, (uint32_t)*position);
        if (!copy_range(out, position, object->input, section->body, section->size))
            return false;
    }
    if (section->count != 0) {
        size_t relocations = fpn_coff_u32(header + 24);
        size_t prefix = section->relocations - relocations;
        size_t count = (size_t)section->count * COFF_RELOCATION + prefix;
        set_u32(header + 24, (uint32_t)*position);
        if (!copy_range(out, position, object->input, relocations, count))
            return false;
    } else {
        set_u32(header + 24, 0);
    }
    return true;
}

static void clear_file_names(uint8_t *table, size_t count)
{
    for (size_t i = 0; i < count;) {
        uint8_t *symbol = table + i * COFF_SYMBOL;
        size_t aux = symbol[17];
        if (symbol[16] == 103) /* IMAGE_SYM_CLASS_FILE */
            memset(symbol + COFF_SYMBOL, 0, aux * COFF_SYMBOL);
        i += aux + 1;
    }
}

static bool write_member(FILE *output, const FpnCoffObject *object, size_t number)
{
    uint8_t *data = malloc(object->input.length);
    if (!data)
        return false;
    size_t position = COFF_HEADER + object->section_count * COFF_SECTION;
    memcpy(data, object->input.bytes, position);
    set_u32(data + 4, 0); /* COFF timestamp. */
    bool ok = true;
    for (size_t j = 0; j < object->section_count && ok; ++j)
        ok = copy_section(data, &position, object, j);
    size_t symbols = fpn_coff_u32(data + 8);
    set_u32(data + 8, (uint32_t)position);
    size_t symbol_start = position;
    size_t strings = symbols + object->symbol_count * COFF_SYMBOL;
    size_t extent = strings + fpn_coff_u32(object->input.bytes + strings);
    if (ok)
        ok = copy_range(data, &position, object->input, symbols, extent - symbols);
    if (ok) {
        clear_file_names(data + symbol_start, object->symbol_count);
        char name[16], header[61];
        snprintf(name, sizeof(name), "%08zu.obj/", number);
        int length = snprintf(header, sizeof(header), "%-16s%-12u%-6u%-6u%-8u%-10zu`\n",
                              name, 0u, 0u, 0u, 644u, position);
        ok = length == 60 && fwrite(header, 1, 60, output) == 60 &&
             fwrite(data, 1, position, output) == position;
        if (ok && (position & 1u))
            ok = fputc('\n', output) != EOF;
    }
    free(data);
    return ok;
}

static bool compact_archive(const FpnCoff *archive, const char *path)
{
    FILE *output = fpas_bootstrap_open(path, "wb");
    if (!output)
        return false;
    bool ok = fwrite("!<arch>\n", 1, 8, output) == 8;
    for (size_t i = 0; i < archive->count && ok; ++i)
        ok = write_member(output, &archive->objects[i], i);
    if (fclose(output) != 0)
        ok = false;
    if (!ok) {
        fprintf(stderr, "Cannot write COFF archive: %s\n", path);
        (void)fpas_bootstrap_remove(path);
    }
    return ok;
}

static int run(int argc, char **argv)
{
    if (argc != 3) {
        fputs("Usage: fpas-coff-archive SOURCE OUTPUT\n", stderr);
        return EXIT_FAILURE;
    }
    FpnObjectBytes bytes = {0};
    FpnCoff archive = {0};
    bool ok = read_file(argv[1], &bytes) && fpn_coff_archive(&archive, bytes) &&
              compact_archive(&archive, argv[2]);
    fpn_coff_close(&archive);
    free((void *)bytes.bytes);
    if (!ok) {
        fprintf(stderr, "Cannot package COFF archive %s\n", argv[1]);
        return EXIT_FAILURE;
    }
    return EXIT_SUCCESS;
}

FPAS_BOOTSTRAP_MAIN(run)
