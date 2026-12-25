/* [Documentation](../../../docs/pascal/program-structure/runtime/native-execution.md#native-scheduling) */

#ifndef FPAS_NATIVE_TASKS_H
#define FPAS_NATIVE_TASKS_H

#include "runtime/runtime.h"

#include <stdbool.h>
#include <stddef.h>

/* A graph edge selects a caller capture or a preceding node result. */
typedef struct {
    uint32_t index;
    uint32_t from_node;
} FpnGraphEdge;

/* A native routine and its contiguous argument edges. Offsets are relative to each field. */
typedef struct {
    int64_t routine_offset;
    int64_t name_offset;
    uint32_t first_edge, edge_count;
} FpnGraphNode;

/* Read-only graph data in an executable. The edges immediately follow nodes. */
typedef struct {
    uint32_t count, edge_count;
    FpnGraphNode nodes[];
} FpnGraph;

/* Task mode bits shared with Runtime.Layout. */
enum { FPN_TASK_CPU = 256u, FPN_TASK_GENERATE = 512u };

enum { FPN_TRACE_LIMIT = 64 };

/* One frame captured before unwinding. Strings refer to the native executable. */
typedef struct {
    const char *routine, *path;
    uint32_t line;
} FpnTraceFrame;

/* A failure survives native stack unwinding. A nonzero value roots its message or typed assertion record. */
typedef struct {
    uintptr_t value;
    uint32_t code;
    const int32_t *assertion_layouts; /* Borrowed from the native image. */
    uint32_t assertion_type;
    char text[384];
    FpnTraceFrame trace[FPN_TRACE_LIMIT];
    size_t trace_count;
    bool trace_truncated;
} FpnFailure;

/* Each suspended native task keeps its own roots, borrows, and unwind state. */
typedef struct FpnExecution {
    FpnFrame *frames;
    const struct FpnExecution *parent; /* Borrowed execution that is joining this task. */
    uintptr_t borrows;
    struct FpnExecution *arc_next, **arc_link;
    FpnFailure failure;
    size_t cleanup;
    bool draining, cancelled, failed;
} FpnExecution;

/* Scalar links used to check cancellation across nested task groups. */
typedef struct FpnCancellation {
    const struct FpnCancellation *parent;
    const size_t *cleanup;
    const bool *draining, *stopping;
} FpnCancellation;

/* Check cancellation or yield at a code-generated safepoint. */
void fpn_poll(void);
/* Platform execution contexts for cooperative native tasks. */
typedef struct FpnContext FpnContext;

#endif
