/* [Documentation](../../../docs/pascal/program-structure/runtime/native-execution.md#native-scheduling) */

#include "codegen/target.h"

#if defined(FPN_TARGET_OS_WINDOWS)
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#elif defined(FPN_TARGET_OS_LINUX) && defined(FPN_TARGET_CRT_GLIBC)
#define _GNU_SOURCE
#include <sys/mman.h>
#include <ucontext.h>
#else
#error "Add the native task context ABI checks for this target"
#endif

#include "runtime/host_layout.h"
#include "runtime/layout.h"
#include "runtime/task_layout.h"

#ifdef FPN_TARGET_OS_WINDOWS
typedef struct {
    FpnContext *next;
    void *fiber;
    bool owned;
} ContextLayout;

_Static_assert(sizeof(ContextLayout) == 24 && offsetof(ContextLayout, fiber) == 8 &&
               offsetof(ContextLayout, owned) == 16, "Windows task context layout");

_Static_assert(offsetof(NT_TIB, FiberData) == 0x20, "Windows x64 current fiber slot");
#else
typedef struct {
    FpnContext *next;
    void *mapping;
    size_t extent;
    ucontext_t machine;
} ContextLayout;

_Static_assert(sizeof(ContextLayout) == 992 && offsetof(ContextLayout, mapping) == 8 &&
               offsetof(ContextLayout, extent) == 16 && offsetof(ContextLayout, machine) == 24 &&
               offsetof(ContextLayout, machine.uc_link) == 32 && offsetof(ContextLayout, machine.uc_stack.ss_sp) == 40 &&
               offsetof(ContextLayout, machine.uc_stack.ss_flags) == 48 &&
               offsetof(ContextLayout, machine.uc_stack.ss_size) == 56, "Linux task context layout");
_Static_assert(PROT_NONE == 0 && (PROT_READ | PROT_WRITE) == 3 &&
               (MAP_PRIVATE | MAP_ANONYMOUS) == 34, "Linux task stack flags");
#endif
_Static_assert(offsetof(ContextLayout, next) == 0, "Task context pool link");
