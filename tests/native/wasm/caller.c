// [Documentation](../../../docs/pascal/program-structure/compiler/web.md)

#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>

typedef struct { int32_t x, y; } point;
// Mirror the mixed layout in WasmLayoutAndCallingConvention.
typedef struct {
    uint8_t tag;
    uint8_t *data;
    uint64_t count;
    uint8_t *optional;
    void (*callback)(void);
    uint8_t *pair[2];
} mixed;

_Static_assert(sizeof(mixed) == 32 && _Alignof(mixed) == 8, "mixed layout");
_Static_assert(offsetof(mixed, tag) == 0 && offsetof(mixed, data) == 4 &&
               offsetof(mixed, count) == 8 && offsetof(mixed, optional) == 16 &&
               offsetof(mixed, callback) == 20 && offsetof(mixed, pair) == 24, "mixed offsets");
_Static_assert(sizeof(point) == 8 && _Alignof(point) == 4 && offsetof(point, y) == 4, "point ABI");

extern point web_round(point value, point (*callback)(point));
extern int web_ui(int op, int arg, const char *text, unsigned length);

static point swap(point p) { return (point){p.y, p.x}; }

// Request bytes through the shared allocator. Verify callback ABI and a UTF-8 frame.
__attribute__((export_name("probe"))) int probe(unsigned bytes) {
    if (bytes > 1u << 25) return 0;
    void *block = malloc(bytes);
    if (!block) return 0;
    const char message[] = "Grüße";
    point result = web_round((point){-5, 37}, swap);
    int ok = result.x == 37 && result.y == -5 &&
        web_ui(2, 0, NULL, 0) == 0 &&
        web_ui(10, 0, message, sizeof(message) - 1) == 0 &&
        web_ui(3, 0, NULL, 0) == 0;
    free(block);
    return ok;
}
