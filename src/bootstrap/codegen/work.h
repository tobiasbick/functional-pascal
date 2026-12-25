/* [Documentation](../../../docs/pascal/program-structure/compiler/compiler-ir.md#native-emission) */

#ifndef FPAS_CODEGEN_WORK_H
#define FPAS_CODEGEN_WORK_H

#include "codegen/image.h"

/* Borrowed output buffer, relative fixups, and target addresses for one code section. */
typedef struct {
    uint8_t *image;
    size_t size, base;
    const FpnFixup *fixups;
    size_t count;
    const size_t *functions;
    size_t function_count;
    const size_t *instructions;
    size_t instruction_count;
    const size_t *imports, *overrides;
    size_t import_count;
    const size_t *platform_slots;
    size_t platform_count, platform_stride;
    size_t object_offset;
    const size_t *hooks;
    size_t hook_count;
    const size_t *callbacks;
    size_t symbol_cache, symbol_count, global_data;
} FpnFixupWork;

/* Verified IR, one mark and one queue slot per function, and the resulting execution flags. */
typedef struct {
    const FpasProgram *program;
    bool *visited;
    size_t *queue, *effects;
} FpnReachabilityWork;

/* A borrowed object section, or zero-filled storage when bytes is NULL. */
typedef struct {
    size_t alignment;
    const uint8_t *bytes;
    size_t size;
    size_t *file_offset;
    uint32_t *rva;
    size_t offset;
} FpnPlacementSection;

/* Sections in link order with the current output extent and optional PE image base RVA. */
typedef struct {
    FpnPlacementSection *sections;
    size_t count;
    FpnBuffer *buffer;
    size_t base, *end;
} FpnPlacementWork;

_Static_assert(sizeof(FpnFixup) == 24 && offsetof(FpnFixup, target) == 16, "Fixup record layout");
_Static_assert(sizeof(FpnFixupWork) == 176 && offsetof(FpnFixupWork, global_data) == 168, "Fixup work layout");
_Static_assert(sizeof(FpnReachabilityWork) == 32 && offsetof(FpnReachabilityWork, effects) == 24,
               "Reachability work layout");
_Static_assert(offsetof(FpasProgram, functions) == 32 && offsetof(FpasProgram, graphs) == 112 &&
               offsetof(FpasProgram, types) == 128 && offsetof(FpasProgram, entry) == 200, "Program layout");
_Static_assert(sizeof(bool) == 1 && sizeof(FpasFunction) == 48 && offsetof(FpasFunction, flags) == 44,
               "Function layout");
_Static_assert(sizeof(FpasGlobal) == 16 && sizeof(FpasGraph) == 32 && sizeof(FpasGraphNode) == 24 &&
               sizeof(FpasTypeDescriptor) == 32 && offsetof(FpasTypeDescriptor, as.record.release_index) == 16,
               "IR descriptor layout");
_Static_assert(sizeof(FpnPlacementSection) == 48 && offsetof(FpnPlacementSection, offset) == 40,
               "Placement section layout");
_Static_assert(sizeof(FpnPlacementWork) == 40 && offsetof(FpnPlacementWork, end) == 32,
               "Placement work layout");

/* Assign section addresses and append bytes to an emitter-owned buffer. */
bool fpn_place_sections(FpnBuffer *buffer, FpnPlacementSection *sections, size_t count, size_t base);

/* Apply the C bootstrap's code-relative fixups. */
bool fpn_bootstrap_fixups(const FpnFixupWork *work);
/* Find the routines needed by the C bootstrap's output. */
bool fpn_bootstrap_reachability(const FpnReachabilityWork *work);
/* Plan or write section placement in the C bootstrap. */
bool fpn_bootstrap_placement(FpnPlacementWork const *work, bool write);
/* Write the platform header from count layout entries to output of size length. Return true on success. */
bool fpn_bootstrap_header(const uintptr_t *layout, size_t count, uint8_t *output, size_t length);

#endif
