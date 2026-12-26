/* [Documentation](../../../../docs/pascal/program-structure/compiler/native-compiler.md) */

#ifndef FPAS_CODEGEN_X64_H
#define FPAS_CODEGEN_X64_H

#include "codegen/image.h"

/* x86-64 general-purpose register indices and target ABI argument registers. */
enum { RAX, RCX, RDX, RBX, RSP, RBP, RSI, RDI, R8, R9, R10, R11 };
#ifdef FPN_TARGET_ABI_WIN64
enum { ARG0 = RCX, ARG1 = RDX, ARG2 = R8, ARG3 = R9 };
#else
enum { ARG0 = RDI, ARG1 = RSI, ARG2 = RDX, ARG3 = RCX };
#endif

/* Append machine instruction bytes. */
#define FPN_EMIT(code, ...) \
    ((void)fpn_append(&(code)->file, (const uint8_t[]){__VA_ARGS__}, sizeof((const uint8_t[]){__VA_ARGS__})))

/* Emit the indicated machine register, frame, and control-transfer operations. */
void fpn_imm(FpnCode *code, unsigned reg, uint64_t value);
void fpn_mov(FpnCode *code, unsigned to, unsigned from);
void fpn_zero_reg(FpnCode *code, unsigned reg);
void fpn_frame_op(FpnCode *code, uint8_t opcode, unsigned reg, int32_t displacement);
/* Emit the routine header and its trace map. Return the header's image offset. */
size_t fpn_frame_layout(FpnCode *code, const FpasFunction *function, uint32_t parameters,
                        size_t trace_start, uint32_t trace_count);
/* Store a function-local instruction in the active shadow frame. */
void fpn_trace_instruction(FpnCode *code, uint32_t pc);
void fpn_stack_op(FpnCode *code, uint8_t opcode, unsigned reg, uint32_t displacement);
void fpn_relative(FpnCode *code, FpnTarget target, size_t index);
void fpn_call_import(FpnCode *code, FpnImport import);
void fpn_address(FpnCode *code, unsigned reg, FpnTarget target, size_t index);
/* Return the frame displacement of a verified register. */
int32_t fpn_slot(const FpasFunction *function, uint32_t index);

/* Register the executable's global frame and emit initializers in declaration order. */
void fpn_emit_global_start(FpnCode *code);
/* Emit a verified global load or store. */
void fpn_global_instruction(FpnCode *code, const FpasFunction *function, FpasInstruction instruction);
/* Put the address of an accessible global slot in ARG0. */
void fpn_global_address(FpnCode *code, uint32_t index);

/* Emit position-independent value layouts when a reachable assertion compares typed values. */
bool fpn_assertion_layouts(FpnCode *code, const bool *reachable);
/* Emit native graph descriptors and lower task group calls. */
bool fpn_graph_descriptors(FpnCode *code);
void fpn_task_instruction(FpnCode *code, const FpasFunction *function, FpasInstruction instruction);
/* Emit verified process, I/O, and managed value operations. */
bool fpn_system(FpnCode *code, const FpasFunction *function, FpasInstruction instruction, bool update);
/* Mark private array writes in verified fn, excluding the first parameters slots.
 * The caller owns the optional bitmap in updates. Return false on allocation failure. */
bool fpn_array_updates(const FpnCode *code, const FpasFunction *fn, uint32_t parameters, bool **updates);
/* Read an array length, tag or element of storage type storage from the ABI arguments into RAX. */
void fpn_read_object(FpnCode *code, FpnImport op, FpasTypeId storage);
/* Emit untraced allocation and byte, address, and eight-byte access. */
bool fpn_raw_memory(FpnCode *code, const FpasFunction *function, FpasInstruction instruction);
/* Reserve aligned stack bytes and touch each page. Clobber RAX before loading call arguments. */
void fpn_reserve_stack(FpnCode *code, uint32_t bytes);
/* Reserve the routine frame, including scratch storage, and reset its runtime stack cursor. */
void fpn_reserve_frame(FpnCode *code, const FpasFunction *function, uint32_t scratch);
/* Copy value parameters from the argument pointer into raw slots. */
void fpn_runtime_copy_arguments(FpnCode *code, const FpasFunction *function, uint32_t parameters);
/* Emit the native failure exit used by runtime routines. Return its image offset. */
size_t fpn_raw_failure_stub(FpnCode *code);
/* Keep a bound runtime entry reachable even when no managed routine calls it. */
/* Emit one platform stub for each bound runtime entry. */
bool fpn_emit_runtime_entries(FpnCode *code);
/* Install the application overrides for the runtime routines at startup. */
bool fpn_bind_runtime_hooks(FpnCode *code);
/* Return whether a register of the verified type holds a managed reference. */
bool fpn_managed_type(const FpnCode *code, FpasTypeId id);
/* Emit library lists and host-ABI C calls. A runtime routine uses a load-time bound raw call. */
bool fpn_foreign_libraries(FpnCode *code);
bool fpn_foreign_call(FpnCode *code, const FpasFunction *function, FpasInstruction instruction);
/* Emit a load-time bound C call from a runtime routine. */
bool fpn_raw_call(FpnCode *code, const FpasFunction *function, FpasInstruction instruction);
/* Report whether native equality can compare this verified type and its fields. */
bool fpn_comparable(const FpnCode *code, FpasTypeId type);
/* Return whether layout describes an array with Float64 element storage in code. */
bool fpn_float_array(const FpnCode *code, const FpasTypeDescriptor *layout);
/* Return the root type for a structural float comparison descriptor, or FPAS_NONE. */
FpasTypeId fpn_comparison_root(const FpnCode *code, const FpasFunction *function, FpasInstruction op);
/* Emit place and exclusive borrow operations and check accesses to their roots. */
bool fpn_place_instruction(FpnCode *code, const FpasFunction *function, FpasInstruction instruction);
void fpn_check_access(FpnCode *code, const FpasFunction *function, FpasInstruction instruction,
                      const bool *local_places);

/* Recognize and normalize primitive integers up to 64 bits. The value is in RAX. */
bool fpn_integer_type(FpasTypeId id);
void fpn_normalize_integer(FpnCode *code, FpasTypeId id);
/* Return the storage type of a verified scalar, or the original type for a compound. */
static inline FpasTypeId fpn_storage_type(const FpnCode *code, FpasTypeId id)
{
    return fpas_storage_type(id, fpn_type(code, id));
}
/* Emit checked scalar arithmetic, ordered comparisons, and conversions. */
bool fpn_scalar_arithmetic(FpnCode *code, const FpasFunction *function, FpasInstruction instruction);
bool fpn_scalar_compare(FpnCode *code, const FpasFunction *function, FpasInstruction instruction);
bool fpn_scalar_convert(FpnCode *code, const FpasFunction *function, FpasInstruction instruction);
/* Emit bit operations on verified integer slots. */
bool fpn_integer_bits(FpnCode *code, const FpasFunction *function, FpasInstruction instruction);

/* Emit Float64 operations and Int64 conversions on verified, eight-byte frame slots. */
bool fpn_float64(FpnCode *code, FpasInstruction instruction, int32_t target, int32_t left, int32_t right);
bool fpn_sse32(FpnCode *code, uint32_t operation, int32_t target, int32_t left, int32_t right);
void fpn_int64_to_float64(FpnCode *code, int32_t target, int32_t source);
void fpn_float64_to_int64(FpnCode *code, int32_t target, int32_t source);

#endif
