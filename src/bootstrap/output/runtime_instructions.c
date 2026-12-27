/* [Documentation](../../../docs/pascal/program-structure/build/bootstrap-source.md#output-and-storage) */

#include "output/runtime_internal.h"

#include <inttypes.h>

static bool signed_word(FpasTypeId type)
{
    return type >= FPAS_TYPE_INT8 && type <= FPAS_TYPE_INT64;
}

static unsigned word_width(FpasTypeId type)
{
    if (signed_word(type))
        return 8u << (type - FPAS_TYPE_INT8);
    if (type >= FPAS_TYPE_UINT8 && type <= FPAS_TYPE_UINT64)
        return 8u << (type - FPAS_TYPE_UINT8);
    return 64;
}

static void atomic_call(FILE *out, const FpasFunction *fn, FpasInstruction op)
{
    const char *name;
    switch (op.d) {
    case FPAS_ATOMIC_FENCE: fputs("source_fence();\n", out); return;
    case FPAS_CPU_PAUSE: fputs("source_pause();\n", out); return;
    case FPAS_ATOMIC_LOAD: name = "load"; break;
    case FPAS_ATOMIC_STORE: name = "store"; break;
    case FPAS_ATOMIC_EXCHANGE: name = "exchange"; break;
    case FPAS_ATOMIC_COMPARE_EXCHANGE: name = "cas"; break;
    default: name = "add"; break;
    }
    FpasTypeId type = fn->register_types[op.a == FPAS_NONE ? op.b + 2 : op.a];
    unsigned width = word_width(type);
    if (op.a != FPAS_NONE)
        fprintf(out, "r%u = source_normalize((uint64_t)", op.a);
    fprintf(out, "source_%s%u(source_atomic_address(r%u, r%u, %u)", name, width, op.b, op.b + 1, width / 8);
    for (unsigned i = 2; i < op.c; ++i)
        fprintf(out, ", (uint%u_t)r%u", width, op.b + i);
    fputc(')', out);
    if (op.a != FPAS_NONE)
        fprintf(out, ", %u, %u)", width, signed_word(type));
    fputs(";\n", out);
}

static void call_target(const Source *source, uint32_t index, const FpasSignature *sig)
{
    uint32_t entry = fpas_function_entry(source->program->functions[index].flags);
    if (!entry) {
        fpn_source_routine_name(source, index);
        return;
    }
    fprintf(source->stream, "((%s (*)(", fpn_source_c_type(sig->result_type));
    if (!sig->parameter_count)
        fputs("void", source->stream);
    for (uint32_t i = 0; i < sig->parameter_count; ++i)
        fprintf(source->stream, "%s%s", i ? ", " : "", fpn_source_c_type(sig->parameter_types[i]));
    fprintf(source->stream, "))fpn_runtime_bindings[%u].address)", entry);
}

static bool call(const Source *source, FpasInstruction op)
{
    FILE *stream = source->stream;
    bool external = op.opcode == FPAS_OP_CALL_C;
    const FpasSignature *signature;
    if (op.a != FPAS_NONE)
        fprintf(stream, "r%u = (uint64_t)", op.a);
    if (external) {
        const FpasCImport *import = &source->program->c_imports[op.b];
        FpasString name = source->program->strings[import->symbol];
        fprintf(stream, "%.*s", (int)name.length, name.bytes);
        signature = &source->program->types[import->signature].as.callable;
    } else {
        signature = &source->program->types[source->program->functions[op.b].signature].as.callable;
        call_target(source, op.b, signature);
    }
    fputc('(', stream);
    for (uint32_t i = 0; i < op.d; ++i) {
        const char *type = fpn_source_c_type(signature->parameter_types[i]);
        if (!type)
            return false;
        fprintf(stream, "%s(%s)r%u", i ? ", " : "", type, op.c + i);
    }
    fputs(");\n", stream);
    return true;
}

static void literal(FILE *stream, FpasString value)
{
    fputc('"', stream);
    for (size_t i = 0; i < value.length; ++i)
        fprintf(stream, "\\%03o", (unsigned)(unsigned char)value.bytes[i]);
    fputc('"', stream);
}

bool fpn_source_instruction(const Source *source, const FpasFunction *fn, FpasInstruction op, uint32_t pc, bool no_return)
{
    FILE *out = source->stream;
    uint32_t a = op.a, b = op.b, c = op.c, d = op.d;
    fputs("    ", out);
    switch (op.opcode) {
    case FPAS_OP_ATOMIC: atomic_call(out, fn, op); break;
    case FPAS_OP_LOAD_CONST: {
        FpasTypeId type = fn->register_types[a];
        unsigned width = word_width(type);
        uint64_t bits = source->program->constants[b].value.low;
        if (signed_word(type) && width < 64 && (bits & (UINT64_C(1) << (width - 1))))
            bits |= UINT64_MAX << width;
        fprintf(out, "r%u = UINT64_C(0x%016" PRIx64 ");\n", a, bits);
        break;
    }
    case FPAS_OP_COPY: fprintf(out, "r%u = r%u;\n", a, b); break;
    case FPAS_OP_CLEAR: fprintf(out, "r%u = 0;\n", a); break;
    case FPAS_OP_RETURN: fprintf(out, "return (%s)r%u;\n",
        fpn_source_c_type(source->program->types[fn->signature].as.callable.result_type), a); break;
    case FPAS_OP_RETURN_VOID: fputs(no_return ? "SOURCE_UNREACHABLE();\n" : "return;\n", out); break;
    case FPAS_OP_JUMP: fprintf(out, "goto at_%u;\n", a); break;
    case FPAS_OP_BRANCH: fprintf(out, "if (r%u) goto at_%u; else goto at_%u;\n", a, b, c); break;
    case FPAS_OP_CALL: case FPAS_OP_CALL_C: return call(source, op);
    case FPAS_OP_ADD: case FPAS_OP_SUB: case FPAS_OP_MUL: {
        FpasTypeId type = fn->register_types[a];
        const char *operation = op.opcode == FPAS_OP_ADD ? "add" : op.opcode == FPAS_OP_SUB ? "sub" : "mul";
        fprintf(out, "r%u = source_%s(r%u, r%u, %u, %u);\n",
            a, operation, b, c, word_width(type), signed_word(type));
        break;
    }
    case FPAS_OP_NEG: {
        FpasTypeId type = fn->register_types[a];
        fprintf(out, "r%u = source_sub(0, r%u, %u, %u);\n", a, b, word_width(type), signed_word(type));
        break;
    }
    case FPAS_OP_IDIV: case FPAS_OP_MOD: {
        FpasTypeId type = fn->register_types[a];
        fprintf(out, "r%u = source_division(r%u, r%u, %u, %u, %u);\n",
            a, b, c, word_width(type), signed_word(type), op.opcode == FPAS_OP_MOD);
        break;
    }
    case FPAS_OP_COMPARE: {
        static const char *const symbols[] = {"==", "!=", "<", "<=", ">", ">="};
        const char *cast = signed_word(fn->register_types[b]) ? "(int64_t)" : "";
        fprintf(out, "r%u = %sr%u %s %sr%u;\n", a, cast, b, symbols[d], cast, c);
        break;
    }
    case FPAS_OP_CONVERT: {
        FpasTypeId to = fn->register_types[a];
        fprintf(out, "r%u = source_convert(r%u, %u, %u, %u);\n",
            a, b, word_width(to), signed_word(fn->register_types[b]), signed_word(to));
        break;
    }
    case FPAS_OP_BOOL_NOT: fprintf(out, "r%u = !r%u;\n", a, b); break;
    case FPAS_OP_BIT_AND: case FPAS_OP_BIT_OR: case FPAS_OP_BIT_XOR: case FPAS_OP_BIT_NOT: {
        FpasTypeId type = fn->register_types[a];
        static const char symbols[] = {'&', '|', '^'};
        fprintf(out, "r%u = source_normalize(", a);
        if (op.opcode == FPAS_OP_BIT_NOT)
            fprintf(out, "~r%u", b);
        else
            fprintf(out, "r%u %c r%u", b, symbols[op.opcode - FPAS_OP_BIT_AND], c);
        fprintf(out, ", %u, %u);\n", word_width(type), signed_word(type));
        break;
    }
    case FPAS_OP_SHL: case FPAS_OP_SHR: {
        FpasTypeId type = fn->register_types[a];
        fprintf(out, "r%u = source_shift(r%u, r%u, %u, %u, %u);\n",
            a, b, c, word_width(type), signed_word(type), op.opcode == FPAS_OP_SHR);
        break;
    }
    case FPAS_OP_ALLOC: fprintf(out, "r%u = fpn_raw_allocate(r%u);\n", a, b); break;
    case FPAS_OP_FREE: fprintf(out, "fpn_raw_free(r%u);\n", a); break;
    case FPAS_OP_LOAD_U64: case FPAS_OP_LOAD_ADDRESS: case FPAS_OP_LOAD_U8:
        fprintf(out, "r%u = source_load(r%u, r%u, %u);\n", a, b, c, op.opcode == FPAS_OP_LOAD_U8 ? 1u : 8u);
        break;
    case FPAS_OP_STORE_U64: case FPAS_OP_STORE_ADDRESS: case FPAS_OP_STORE_U8:
        fprintf(out, "source_store(r%u, r%u, r%u, %u);\n", a, b, c, op.opcode == FPAS_OP_STORE_U8 ? 1u : 8u);
        break;
    case FPAS_OP_ZERO_MEMORY: fprintf(out, "source_zero(r%u, r%u);\n", a, b); break;
    case FPAS_OP_COPY_MEMORY: fprintf(out, "source_copy(r%u, r%u, r%u);\n", a, b, c); break;
    case FPAS_OP_RUNTIME_SERVICE: fprintf(out, "r%u = fpn_runtime_service(r%u, r%u, r%u, r%u);\n",
        a, b, b + 1, b + 2, b + 3); break;
    case FPAS_OP_INVOKE_NATIVE:
        fprintf(out, "r%u = ((FpnRoutine)(uintptr_t)r%u)((const uintptr_t *)(uintptr_t)r%u, r%u);\n",
                a, b, c, d);
        break;
    case FPAS_OP_RUNTIME_STACK:
        fprintf(out, "r%u = (uintptr_t)stack_%u;\n", a, pc);
        break;
    case FPAS_OP_RUNTIME_IMAGE:
        switch (b) {
        case FPAS_IMAGE_STORAGE:
            fprintf(out, "r%u = (uintptr_t)storage_%u;\n", a, pc);
            break;
        case FPAS_IMAGE_BINDINGS:
            fprintf(out, "r%u = (uintptr_t)fpn_runtime_bindings;\n", a);
            break;
        case FPAS_IMAGE_ENVIRONMENT:
            fprintf(out, "r%u = SOURCE_ENVIRONMENT;\n", a);
            break;
        case FPAS_IMAGE_CURRENT_FIBER:
            fprintf(out, "r%u = SOURCE_CURRENT_FIBER;\n", a);
            break;
        case FPAS_IMAGE_EXECUTION_CELLS:
            fprintf(out, "r%u = (uintptr_t)fpn_execution_cells;\n", a);
            break;
        case FPAS_IMAGE_FRAME_POINTER:
            fprintf(out, "r%u = 0;\n", a);
            break;
        default: return false;
        }
        break;
    case FPAS_OP_STATIC_TEXT:
        fprintf(out, "r%u = (uintptr_t)", a);
        literal(out, source->program->strings[b]);
        fputs(";\n", out);
        break;
    case FPAS_OP_RUNTIME_CALLBACK:
        fprintf(out, "r%u = (uintptr_t)", a);
        if (fpas_function_entry(source->program->functions[b].flags))
            fprintf(out, "fpn_runtime_bindings[%u].address", fpas_function_entry(source->program->functions[b].flags));
        else
            fpn_source_routine_name(source, b);
        fputs(";\n", out);
        break;
    case FPAS_OP_SSE32:
        if (!d) {
            fprintf(out, "r%u = SOURCE_MXCSR;\n", a);
        } else {
            char symbol = d == FPAS_OP_ADD ? '+' : d == FPAS_OP_SUB ? '-' : d == FPAS_OP_MUL ? '*' : '/';
            fprintf(out, "r%u = source_binary32(source_float32(r%u) %c source_float32(r%u));\n",
                a, b, symbol, c);
        }
        break;
    case FPAS_OP_RAW_ABORT: fputs("fpn_raw_fail();\n", out); break;
    default: return false;
    }
    return true;
}
