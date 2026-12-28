/* [Documentation](../../../../docs/pascal/program-structure/compiler/native-compiler.md) */

#include "codegen/pe/coff.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { ARCHIVE_HEADER = 60 };

uint16_t fpn_coff_u16(const uint8_t *bytes)
{
    uint16_t value;
    memcpy(&value, bytes, sizeof(value));
    return value;
}

uint32_t fpn_coff_u32(const uint8_t *bytes)
{
    uint32_t value;
    memcpy(&value, bytes, sizeof(value));
    return value;
}

static bool span(size_t extent, size_t offset, size_t count)
{
    return offset <= extent && count <= extent - offset;
}

static bool read_section(FpnCoffSection *section, FpnObjectBytes object, const uint8_t *header)
{
    const uint32_t flags = fpn_coff_u32(header + 36);
    if ((flags & UINT32_C(0x02000800)) != 0 || (flags & UINT32_C(0x40000000)) == 0)
        return true;
    const bool writable = (flags & UINT32_C(0x80000000)) != 0;
    const bool executable = (flags & UINT32_C(0x20000000)) != 0;
    if (writable && executable)
        return false;
    uint32_t align = (flags >> 20) & 15u;
    if (align > 13)
        return false;
    section->alignment = align == 0 ? 1u : 1u << (align - 1);
    section->group = writable ? COFF_DATA : executable ? COFF_TEXT : COFF_READONLY;
    if (memcmp(header, ".pdata", 6) == 0 && (header[6] == 0 || header[6] == '$')) {
        section->group = COFF_UNWIND;
        section->alignment = 4;
    }
    section->size = fpn_coff_u32(header + 16);
    section->body = fpn_coff_u32(header + 20);
    section->relocations = fpn_coff_u32(header + 24);
    section->count = fpn_coff_u16(header + 32);
    if (section->body == 0 && (flags & UINT32_C(0x00000080)) == 0 && section->size != 0)
        return false;
    if (section->body && !span(object.length, section->body, section->size))
        return false;
    if ((flags & UINT32_C(0x01000000)) != 0) {
        if (section->count != UINT16_MAX || !span(object.length, section->relocations, COFF_RELOCATION))
            return false;
        uint32_t count = fpn_coff_u32(object.bytes + section->relocations);
        if (count < UINT16_MAX)
            return false;
        section->relocations += COFF_RELOCATION;
        section->count = count - 1;
    }
    return section->count <= object.length / COFF_RELOCATION &&
           span(object.length, section->relocations, (size_t)section->count * COFF_RELOCATION);
}

static bool read_symbol(FpnCoffSymbol *symbol, const uint8_t *record, const uint8_t *strings, size_t length)
{
    if (fpn_coff_u32(record) == 0) {
        uint32_t offset = fpn_coff_u32(record + 4);
        if (offset < 4 || offset >= length || !memchr(strings + offset, 0, length - offset))
            return false;
        symbol->name = (const char *)strings + offset;
    } else {
        memcpy(symbol->short_name, record, 8);
        symbol->name = symbol->short_name;
    }
    symbol->value = fpn_coff_u32(record + 8);
    symbol->section = (int16_t)fpn_coff_u16(record + 12);
    symbol->storage = record[16];
    return true;
}

static bool read_object(FpnCoffObject *object, FpnObjectBytes input)
{
    const uint8_t *bytes = input.bytes;
    if (input.length < COFF_HEADER || fpn_coff_u16(bytes) != FPN_PE_MACHINE ||
        fpn_coff_u16(bytes + 16) != 0)
        return false;
    object->input = input;
    size_t sections = fpn_coff_u16(bytes + 2);
    size_t symbols = fpn_coff_u32(bytes + 12);
    size_t position = fpn_coff_u32(bytes + 8);
    if (sections == 0 || !span(input.length, COFF_HEADER, sections * COFF_SECTION) ||
        symbols == 0 || symbols > input.length / COFF_SYMBOL ||
        !span(input.length, position, symbols * COFF_SYMBOL + 4))
        return false;
    const uint8_t *strings = bytes + position + symbols * COFF_SYMBOL;
    size_t length = fpn_coff_u32(strings);
    if (length < 4 || !span(input.length, (size_t)(strings - bytes), length))
        return false;
    object->sections = calloc(sections, sizeof(*object->sections));
    object->symbols = calloc(symbols, sizeof(*object->symbols));
    if (!object->sections || !object->symbols)
        return false;
    object->section_count = sections;
    object->symbol_count = symbols;
    for (size_t i = 0; i < sections; ++i)
        if (!read_section(&object->sections[i], input, bytes + COFF_HEADER + i * COFF_SECTION))
            return false;
    for (size_t i = 0; i < symbols;) {
        const uint8_t *record = bytes + position + i * COFF_SYMBOL;
        size_t auxiliary = record[17];
        FpnCoffSymbol *symbol = &object->symbols[i];
        if (auxiliary > symbols - i - 1 || !read_symbol(symbol, record, strings, length) ||
            (symbol->section > 0 && (size_t)symbol->section > sections))
            return false;
        if (symbol->storage == 105 && auxiliary != 0)
            symbol->weak = fpn_coff_u32(record + COFF_SYMBOL);
        i += auxiliary + 1;
    }
    return true;
}

static bool add_member(FpnCoff *link, FpnObjectBytes object)
{
    if (link->count == link->capacity) {
        size_t capacity = link->capacity == 0 ? 16 : link->capacity * 2;
        if (capacity > FPN_LIMIT / sizeof(*link->objects))
            return false;
        FpnCoffObject *objects = realloc(link->objects, capacity * sizeof(*objects));
        if (!objects)
            return false;
        link->capacity = capacity;
        link->objects = objects;
    }
    FpnCoffObject *next = &link->objects[link->count++];
    *next = (FpnCoffObject){0};
    return read_object(next, object);
}

bool fpn_coff_archive(FpnCoff *link, FpnObjectBytes archive)
{
    if (archive.length < 8 || memcmp(archive.bytes, "!<arch>\n", 8) != 0)
        return false;
    for (size_t position = 8; position < archive.length;) {
        if (!span(archive.length, position, ARCHIVE_HEADER))
            return false;
        const uint8_t *header = archive.bytes + position;
        if (memcmp(header + 58, "`\n", 2) != 0)
            return false;
        size_t size = 0;
        size_t i = 48;
        for (; i < 58 && header[i] >= '0' && header[i] <= '9'; ++i) {
            size_t digit = (size_t)(header[i] - '0');
            if (size > (FPN_LIMIT - digit) / 10u)
                return false;
            size = size * 10u + digit;
        }
        for (; i < 58 && header[i] == ' '; ++i) {}
        position += ARCHIVE_HEADER;
        size_t padded = size + (size & 1u);
        if (i != 58 || !span(archive.length, position, padded))
            return false;
        bool index = header[0] == '/' && (header[1] < '0' || header[1] > '9');
        if (!index && !add_member(link, (FpnObjectBytes){archive.bytes + position, size})) {
            fprintf(stderr, "fpas-native: invalid COFF member %.16s\n", (const char *)header);
            return false;
        }
        position += padded;
    }
    return true;
}

static int compare_definitions(const void *left, const void *right)
{
    const FpnCoffDefinition *a = left, *b = right;
    int names = strcmp(a->symbol->name, b->symbol->name);
    if (names != 0)
        return names;
    bool a_defined = a->symbol->section > 0, b_defined = b->symbol->section > 0;
    if (a_defined != b_defined)
        return a_defined ? -1 : 1;
    if (!a_defined && a->symbol->value != b->symbol->value)
        return a->symbol->value > b->symbol->value ? -1 : 1;
    if (a->object != b->object)
        return a->object < b->object ? -1 : 1;
    return a->symbol < b->symbol ? -1 : a->symbol != b->symbol;
}

bool fpn_coff_open(FpnCoff *link, const FpnCode *code)
{
    if (!fpn_coff_archive(link, code->runtime))
        return false;
    size_t count = 0;
    for (size_t i = 0; i < link->count; ++i)
        count += link->objects[i].symbol_count;
    if (count == 0 || count > FPN_LIMIT / sizeof(*link->definitions))
        return false;
    link->definitions = malloc(count * sizeof(*link->definitions));
    if (!link->definitions)
        return false;
    for (size_t i = 0; i < link->count; ++i) {
        const FpnCoffObject *object = &link->objects[i];
        for (size_t j = 0; j < object->symbol_count; ++j) {
            FpnCoffSymbol *symbol = &object->symbols[j];
            bool defined = symbol->section > 0 && object->sections[symbol->section - 1].group != COFF_IGNORE;
            bool common = symbol->section == 0 && symbol->value != 0;
            if (symbol->storage == 2 && (defined || common))
                link->definitions[link->definition_count++] = (FpnCoffDefinition){symbol, object};
        }
    }
    qsort(link->definitions, link->definition_count, sizeof(*link->definitions), compare_definitions);
    return true;
}

void fpn_coff_close(FpnCoff *link)
{
    for (size_t i = 0; i < link->count; ++i) {
        free(link->objects[i].sections);
        free(link->objects[i].symbols);
    }
    free(link->objects);
    free(link->definitions);
}
