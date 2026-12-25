/* [Documentation](../../../docs/pascal/program-structure/compiler/native-compiler.md) */

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#define EXPORT __declspec(dllexport)
#else
#define _GNU_SOURCE
#include <pthread.h>
#include <sched.h>
#include <time.h>
#define EXPORT
#endif

#include <inttypes.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void *active[4];
static size_t inspected;
static size_t released;

/* Identify a task's OS thread and detect when the runtime can borrow two CPU workers. */
EXPORT uint64_t fixture_thread_id(void)
{
#ifdef _WIN32
    return GetCurrentThreadId();
#else
    return (uint64_t)(uintptr_t)pthread_self();
#endif
}

EXPORT int64_t fixture_has_two_cpu_workers(void)
{
#ifdef _WIN32
    DWORD_PTR allowed;
    DWORD_PTR system;
    unsigned count = 0;
    if (!GetProcessAffinityMask(GetCurrentProcess(), &allowed, &system)) {
        return 0;
    }
    while (allowed != 0) {
        allowed &= allowed - 1;
        ++count;
    }
    return count >= 3;
#else
    cpu_set_t allowed;
    return sched_getaffinity(0, sizeof(allowed), &allowed) == 0 && CPU_COUNT(&allowed) >= 3;
#endif
}

/* Announce that the calling thread is in C, then wait for a file from FPAS. */
EXPORT double fixture_wait_for_reply(const char *reply)
{
    FILE *entered = fopen("entered", "wb");
    if (entered == NULL || fclose(entered) != 0) {
        return -1.0;
    }

    for (unsigned attempt = 0; attempt < 1000; ++attempt) {
        FILE *response = fopen(reply, "rb");
        if (response != NULL) {
            if (fclose(response) != 0 || strcmp(reply, "reply-42") != 0) {
                return -1.0;
            }
            return 42.5;
        }
#ifdef _WIN32
        Sleep(10);
#else
        const struct timespec delay = {0, 10000000};
        nanosleep(&delay, NULL);
#endif
    }
    return -1.0;
}

/* Exercise integer-register and stack argument positions, including a UTF-8 pointer. */
EXPORT int64_t fixture_inspect(const char *text, int64_t a, int64_t b, int64_t c, int64_t d, int64_t e)
{
    if (strcmp(text, "FPAS") != 0 || (a != 28 && a != 29) || b != 2 || c != 3 || d != 4 || e != 5) {
        abort();
    }
    ++inspected;
    return a + b + c + d + e;
}

/* Check both register classes and the interleaved overflow arguments. */
EXPORT float fixture_mixed(double a, int8_t first, float b, uint16_t second, double c, int32_t third,
                           float d, uint64_t fourth, double e, int64_t fifth, float f, int16_t sixth,
                           int64_t seventh, double g, const char *text, float h, double i, float j)
{
    if (a != 0.5 || b != 1.5f || c != 2.5 || d != 3.5f || e != 4.5 || f != 5.5f ||
        g != 6.5 || h != 7.5f || i != 8.5 || j != 9.5f || first != -1 || second != 60000 ||
        third != -3 || fourth != UINT64_C(0xf000000000000000) || fifth != 5 ||
        sixth != -6 || seventh != 7 || strcmp(text, u8"Gr\u00fc\u00dfe") != 0) {
        abort();
    }
    return j + 0.25f;
}

/* Return a double through the vector return register. */
EXPORT double fixture_float64(double value)
{
    return value * 2.0;
}

/* Supply invalid values to test the native C return boundary. */
EXPORT float fixture_infinite(void)
{
    return INFINITY;
}

EXPORT double fixture_nan(void)
{
    return NAN;
}

/* Acquire a foreign allocation under an opaque integer identifier. */
EXPORT int64_t fixture_acquire(int64_t id)
{
    if (id < 1 || id > 3 || active[id] != NULL) {
        abort();
    }
    active[id] = malloc(32);
    if (active[id] == NULL) {
        abort();
    }
    return id;
}

/* Reject double release and make ordered cleanup observable. */
EXPORT void fixture_release(int64_t id)
{
    if (id < 1 || id > 3 || active[id] == NULL) {
        abort();
    }
    free(active[id]);
    active[id] = NULL;
    ++released;
    if (printf("release=%" PRId64 "\n", id) < 0 || fflush(stdout) != 0) {
        abort();
    }
}

/* Check the positive run's lifetime and FFI call counts. */
EXPORT void fixture_finish(void)
{
    if (inspected != 401 || released != 4 || puts("native-ok") == EOF || fflush(stdout) != 0) {
        abort();
    }
}

/* Read a temporary string allocation while a native cleanup is running. */
EXPORT void fixture_check_release_text(const char *text)
{
    if (strcmp(text, "release") != 0) {
        abort();
    }
}

static void check_released(void)
{
    if (active[1] != NULL || active[2] != NULL || active[3] != NULL) {
        abort();
    }
}

#ifdef _WIN32
BOOL WINAPI DllMain(HINSTANCE instance, DWORD reason, LPVOID reserved)
{
    (void)instance;
    (void)reserved;
    if (reason == DLL_PROCESS_DETACH) {
        check_released();
    }
    return TRUE;
}
#else
/* Detect foreign allocations that are still reachable from C globals on library unload. */
__attribute__((destructor))
static void unload_check(void)
{
    check_released();
}
#endif
