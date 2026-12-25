/* [Documentation](../../../docs/pascal/program-structure/compiler/native-compiler.md) */

#ifndef FPAS_CODEGEN_TARGET_H
#define FPAS_CODEGEN_TARGET_H

/* CMake selects the native target. Keep the machine identifiers with the CPU. */
#if defined(FPN_TARGET_ARCH_X86_64)
#if !defined(__x86_64__) && !defined(_M_X64)
#error "The C compiler must emit x86-64 code for this bootstrap target"
#endif
#define FPN_PE_MACHINE 0x8664u
#define FPN_ELF_MACHINE EM_X86_64
#define FPN_ELF_RELOC_NONE R_X86_64_NONE
#define FPN_ELF_RELOC_ABSOLUTE R_X86_64_64
#define FPN_ELF_RELOC_GLOBAL R_X86_64_GLOB_DAT
#else
#error "Unsupported native codegen CPU architecture"
#endif

/* The calling convention owns the space below each routine frame. */
#if defined(FPN_TARGET_ABI_WIN64)
enum { FPN_FRAME_RESERVE = 64 };
#elif defined(FPN_TARGET_ABI_SYSV)
enum { FPN_FRAME_RESERVE = 0 };
#else
#error "Unsupported native codegen ABI"
#endif

enum { FPN_PAGE = 4096, FPN_LIMIT = 16 * 1024 * 1024 };

#if defined(FPN_TARGET_FORMAT_PE)
enum { FPN_CODE = 0 };
#elif defined(FPN_TARGET_FORMAT_ELF)
enum { FPN_BASE = 0x400000, FPN_CODE = FPN_PAGE };
#else
#error "Unsupported native executable format"
#endif

/* Loader names depend on the target operating system and C runtime. */
#if defined(FPN_TARGET_OS_LINUX) && defined(FPN_TARGET_CRT_GLIBC)
#define FPN_ELF_OSABI ELFOSABI_NONE
#define FPN_ELF_INTERP "/lib64/ld-linux-x86-64.so.2"
#define FPN_ELF_LIBC "libc.so.6"
#define FPN_ELF_LIBM "libm.so.6"
#define FPN_ELF_LIBSSL "libssl.so.3"
#define FPN_ELF_LIBCRYPTO "libcrypto.so.3"
enum { FPN_DYNAMIC_COUNT = 17 };
#elif !defined(FPN_TARGET_OS_WINDOWS) || !defined(FPN_TARGET_CRT_UCRT)
#error "Unsupported native loader target"
#endif

#endif
