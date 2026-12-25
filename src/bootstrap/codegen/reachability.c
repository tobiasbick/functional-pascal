/* [Documentation](../../../docs/pascal/program-structure/compiler/native-compiler.md) */

#include "codegen/work.h"

#include <stdlib.h>

bool *fpn_reachable(FpnCode *code, size_t function_count)
{
    if (function_count == 0 || function_count > SIZE_MAX / sizeof(size_t)) {
        return NULL;
    }
    size_t *queue = malloc(function_count * sizeof(*queue));
    bool *visited = calloc(function_count, sizeof(*visited));
    if (queue == NULL || visited == NULL) {
        free(queue);
        free(visited);
        return NULL;
    }

    size_t effects = 0;
    const FpnReachabilityWork work = {code->program, visited, queue, &effects};
    bool ok = fpn_bootstrap_reachability(&work);
    free(queue);
    if (!ok) {
        free(visited);
        return NULL;
    }
    code->parallel = (effects & 1u) != 0;
    code->requires_serial_tasks = (effects & 4u) != 0;
    code->global_places = (effects & 2u) != 0;
    return visited;
}
