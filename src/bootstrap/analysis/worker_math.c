/* [Documentation](../../../docs/pascal/program-structure/build/bootstrap-source.md#analysis) */

#include "analysis/analysis.h"

#include <string.h>

bool worker_math_import(Compiler *c, CImport import)
{
    const CLibrary *lib = &c->libraries.data[import.library];
    if (lib->unit->import_name == NONE)
        return false;
    const char *unit = spelling(c, lib->unit->import_name);
    const char *name = spelling(c, lib->name);
    const char *symbol = spelling(c, import.symbol);
    if (strlen(symbol) != c->strings.data[import.symbol].length)
        return false;
#ifdef _WIN32
    const unsigned os = FPAS_OS_WINDOWS;
    const char *file = "ucrtbase.dll", *copy_sign = "_copysign", *scale = "_scalb";
#else
    const unsigned os = FPAS_OS_LINUX;
    const char *file = "libm.so.6", *copy_sign = "copysign", *scale = "ldexp";
#endif
    const char *abi = NULL; /* Parameters, then result: d = double, i = int32. */
    if (!strcmp(unit, "Std.Math") && !strcmp(name, "PlatformMath")) {
        static const char *const unary[] = {
            "acos", "acosh", "asin", "asinh", "atan", "atanh", "cbrt", "ceil", "cos", "cosh",
            "erf", "erfc", "exp", "exp2", "expm1", "floor", "log", "log10", "log1p", "log2",
            "round", "sin", "sinh", "sqrt", "tan", "tanh", "tgamma", "trunc"
        };
        static const char *const binary[] = {"atan2", "fmod", "hypot", "nextafter", "pow", "remainder"};
        for (size_t i = 0; i < sizeof(unary) / sizeof(*unary); ++i)
            if (!strcmp(symbol, unary[i])) abi = "dd";
        for (size_t i = 0; i < sizeof(binary) / sizeof(*binary); ++i)
            if (!strcmp(symbol, binary[i])) abi = "ddd";
        if (!strcmp(symbol, copy_sign)) abi = "ddd";
        if (!strcmp(symbol, scale)) abi = "did";
        if (!strcmp(symbol, "ilogb")) abi = "di";
        if (!strcmp(symbol, "fma")) abi = "dddd";
    } else if (!strcmp(unit, "Std.Text.Format.Scale") && !strcmp(name, "Math") && !strcmp(symbol, copy_sign)) {
        abi = "ddd";
    }
    const Type *sig = type_at(c, import.signature);
    if (!abi || strlen(abi) != (size_t)sig->fields.count + 1)
        return false;
    for (Id i = 0; i <= sig->fields.count; ++i) {
        Id type = i == sig->fields.count ? sig->first : sig->fields.data[i].type;
        Id expected = abi[i] == 'd' ? FPAS_TYPE_FLOAT64 : FPAS_TYPE_INT32;
        if (type != expected)
            return false;
    }
    unsigned matches = 0;
    for (Id i = 0; i < lib->files.count; ++i) {
        if (lib->files.data[i].os == os) {
            if (c->strings.data[lib->files.data[i].file].length != strlen(file) ||
                strcmp(spelling(c, lib->files.data[i].file), file))
                return false;
            ++matches;
        }
    }
    return matches == 1;
}
