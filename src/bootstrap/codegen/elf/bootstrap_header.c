/* [Documentation](../../../../docs/pascal/program-structure/compiler/native-compiler.md#source-and-tests) */

#include "codegen/work.h"

#include <string.h>

#include "codegen/elf/runtime_object.h"

static Elf64_Phdr segment(uint32_t type, uint32_t flags, size_t offset, size_t length, size_t alignment)
{
    return (Elf64_Phdr){.p_type = type, .p_flags = flags, .p_offset = offset, .p_vaddr = FPN_BASE + offset,
                        .p_paddr = FPN_BASE + offset, .p_filesz = length, .p_memsz = length, .p_align = alignment};
}

bool fpn_bootstrap_header(const uintptr_t *layout, size_t count, uint8_t *out, size_t length)
{
    const char interpreter[] = FPN_ELF_INTERP;
    size_t interp_offset = sizeof(Elf64_Ehdr) + 6 * sizeof(Elf64_Phdr);
    if (count != 5 || length != interp_offset + sizeof(interpreter))
        return false;
    Elf64_Ehdr header = {
        .e_ident = {ELFMAG0, ELFMAG1, ELFMAG2, ELFMAG3, ELFCLASS64, ELFDATA2LSB, EV_CURRENT, FPN_ELF_OSABI},
        .e_type = ET_EXEC, .e_machine = FPN_ELF_MACHINE, .e_version = EV_CURRENT, .e_entry = FPN_BASE + FPN_CODE,
        .e_phoff = sizeof(Elf64_Ehdr), .e_ehsize = sizeof(Elf64_Ehdr), .e_phentsize = sizeof(Elf64_Phdr),
        .e_phnum = 6
    };
    Elf64_Phdr headers[] = {
        segment(PT_PHDR, PF_R, sizeof(header), 6 * sizeof(Elf64_Phdr), 8),
        segment(PT_INTERP, PF_R, interp_offset, sizeof(interpreter), 1),
        segment(PT_LOAD, PF_R | PF_X, 0, layout[0], FPN_PAGE),
        segment(PT_LOAD, PF_R | PF_W, layout[1], layout[2] - layout[1], FPN_PAGE),
        segment(PT_DYNAMIC, PF_R | PF_W, layout[3], layout[4], 8),
        {.p_type = PT_GNU_STACK, .p_flags = PF_R | PF_W, .p_align = 16}
    };
    memcpy(out, &header, sizeof(header));
    memcpy(out + sizeof(header), headers, sizeof(headers));
    memcpy(out + interp_offset, interpreter, sizeof(interpreter));
    return true;
}
