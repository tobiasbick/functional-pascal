/* [Documentation](../../../../docs/pascal/program-structure/compiler/compiler-ir.md#native-emission) */

#include "codegen/elf/runtime_object.h"

#include <limits.h>
#include <stdio.h>
#include <string.h>

bool fpn_elf_relocation_uses_got(uint32_t type)
{
    return type == R_X86_64_GOTPCREL || type == R_X86_64_GOTPCRELX || type == R_X86_64_REX_GOTPCRELX;
}

size_t fpn_elf_external_jump(FpnBuffer *file)
{
    /* jmp [rip + disp32]. Patch the displacement after placing the GOT. */
    return fpn_append(file, (const uint8_t[]){0xff, 0x25, 0, 0, 0, 0}, 6);
}

static bool relocation(const FpnRuntimeObject *runtime, const FpnRuntimeSection *table,
                       const FpnRuntimeSection *target, Elf64_Rela rela, FpnBuffer *file)
{
    uint32_t op = ELF64_R_TYPE(rela.r_info);
    size_t index = table->symbol_base + ELF64_R_SYM(rela.r_info);
    if (op == R_X86_64_NONE) {
        return true;
    }
    if (index >= runtime->symbol_count || rela.r_addend < -FPN_LIMIT || rela.r_addend > FPN_LIMIT ||
        (rela.r_offset > target->input.sh_size ||
         (op == R_X86_64_64 ? 8u : 4u) > target->input.sh_size - rela.r_offset)) {
        return false;
    }
    const FpnRuntimeSymbol *symbol = &runtime->symbols[index];
    size_t offset = target->output + rela.r_offset;
    size_t destination = fpn_runtime_symbol_offset(runtime, symbol);
    switch (op) {
    case R_X86_64_64:
        if (symbol->external) {
            return (target->input.sh_flags & SHF_WRITE) != 0 && symbol->dynamic_index != 0;
        }
        if (destination != 0) {
            int64_t absolute = FPN_BASE + (int64_t)destination + rela.r_addend;
            memcpy(file->data + offset, &absolute, sizeof(absolute));
            return true;
        }
        return false;
    case R_X86_64_PC32:
        break;
    case R_X86_64_PLT32:
        if (symbol->external) {
            destination = symbol->jump;
        }
        break;
    case R_X86_64_GOTPCREL:
    case R_X86_64_GOTPCRELX:
    case R_X86_64_REX_GOTPCRELX:
        destination = symbol->got;
        break;
    default:
        return false;
    }
    if (destination == 0) {
        return false;
    }
    int64_t delta = (int64_t)destination + rela.r_addend - (int64_t)offset;
    if (delta < INT32_MIN || delta > INT32_MAX) {
        return false;
    }
    int32_t displacement = (int32_t)delta;
    memcpy(file->data + offset, &displacement, sizeof(displacement));
    return true;
}

bool fpn_bootstrap_elf_relocations(const FpnElfRelocateWork *work)
{
    const FpnRuntimeObject *runtime = work->runtime;
    FpnBuffer output = {.data = work->image, .length = work->extent};
    FpnBuffer *file = &output;
    for (size_t i = 1; i < runtime->symbol_count; ++i) {
        const FpnRuntimeSymbol *symbol = &runtime->symbols[i];
        if (symbol->external) {
            int64_t delta = (int64_t)symbol->got - ((int64_t)symbol->jump + 6);
            if (delta < INT32_MIN || delta > INT32_MAX ||
                symbol->jump > file->length || file->length - symbol->jump < 6) {
                return false;
            }
            int32_t displacement = (int32_t)delta;
            memcpy(file->data + symbol->jump + 2, &displacement, sizeof(displacement));
        }
    }
    for (size_t i = 0; i < runtime->section_count; ++i) {
        const Elf64_Shdr *section = &runtime->sections[i].input;
        if (section->sh_type != SHT_RELA) {
            continue;
        }
        if (section->sh_info >= runtime->section_count ||
            section->sh_entsize != sizeof(Elf64_Rela) || section->sh_size % sizeof(Elf64_Rela) != 0) {
            return false;
        }
        const FpnRuntimeSection *target = &runtime->sections[section->sh_info];
        if (target->output == 0) {
            continue;
        }
        if (section->sh_link >= runtime->section_count || runtime->sections[section->sh_link].input.sh_type != SHT_SYMTAB) {
            return false;
        }
        for (size_t offset = 0; offset < section->sh_size; offset += sizeof(Elf64_Rela)) {
            Elf64_Rela rela;
            memcpy(&rela, runtime->sections[i].bytes + section->sh_offset + offset, sizeof(rela));
            if (!relocation(runtime, &runtime->sections[i], target, rela, file)) {
                fprintf(stderr, "fpas-native: cannot relocate runtime section %zu at offset %llu (type %u)\n",
                        i, (unsigned long long)rela.r_offset, (unsigned)ELF64_R_TYPE(rela.r_info));
                return false;
            }
        }
    }
    return true;
}
