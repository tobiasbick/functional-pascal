/* [Documentation](../../../docs/pascal/program-structure/runtime/native-execution.md#native-scheduling) */

#ifndef FPAS_NATIVE_TASK_STATE_H
#define FPAS_NATIVE_TASK_STATE_H

#include "runtime/tasks.h"

enum { TASK_QUANTUM = 64 };
#define NO_NODE UINT32_MAX

typedef struct FpnTaskGroup Group;

/* A runnable or suspended task and the roots it owns. */
typedef struct FpnTask {
    struct FpnTask *next;
    Group *group;
    FpnContext *context;
    uintptr_t result;
    uint64_t index, ticks;
    uintptr_t *arguments;
    bool finished, reusable, waiting, stop_requested;
    uint32_t lane;
    FpnCancellation cancellation;
    FpnExecution execution;
    uint64_t wait_progress;
    uint64_t wait_deadline;
    uint64_t wait_ticket;
    uintptr_t storage[];
} Task;

typedef enum { PENDING, STARTED, COMPLETE, FAILED, BLOCKED } NodeState;

/* The dependency count and queue links for one graph node. */
typedef struct {
    uint64_t remaining, dependents, next, state;
} Node;

/* A reverse edge and the next edge from the same source node. */
typedef struct {
    uint64_t destination, next;
} Dependent;

/* A join scope. Its raw memory stays live on the owning execution's stack. */
struct FpnTaskGroup {
    Task *owner, *first, *last, *failures, *primary;
    FpnContext *dispatch;
    const FpnGraph *graph;
    const FpnGraphEdge *edges;
    const uintptr_t *captures;
    const struct Object *work;
    uintptr_t argument, *outputs;
    Node *nodes;
    Dependent *links;
    uint64_t count, ready, tail, admitted, width, next_task, failure_index, error_index;
    bool stopping, interrupted, dynamic, generating;
    uint32_t serial;
    FpnContext *idle_contexts;
};

#endif
