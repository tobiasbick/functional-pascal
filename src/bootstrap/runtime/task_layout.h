/* [Documentation](../../../docs/pascal/program-structure/runtime/native-execution.md#native-scheduling) */

#ifndef FPAS_NATIVE_TASK_LAYOUT_H
#define FPAS_NATIVE_TASK_LAYOUT_H

#include "runtime/task_state.h"

/* Match the task fields in Runtime.Layout on both supported x86-64 ABIs. */
#define CHECK_OFFSET(type, field, offset) _Static_assert(offsetof(type, field) == offset, #type "." #field)
CHECK_OFFSET(Task, next, 0);
CHECK_OFFSET(Task, group, 8);
CHECK_OFFSET(Task, context, 16);
CHECK_OFFSET(Task, result, 24);
CHECK_OFFSET(Task, index, 32);
CHECK_OFFSET(Task, ticks, 40);
CHECK_OFFSET(Task, arguments, 48);
CHECK_OFFSET(Task, finished, 56);
CHECK_OFFSET(Task, reusable, 57);
CHECK_OFFSET(Task, waiting, 58);
CHECK_OFFSET(Task, stop_requested, 59);
CHECK_OFFSET(Task, lane, 60);
CHECK_OFFSET(Task, cancellation, 64);
CHECK_OFFSET(Task, execution, 96);
CHECK_OFFSET(Task, wait_progress, 2120);
CHECK_OFFSET(Task, wait_deadline, 2128);
CHECK_OFFSET(Task, wait_ticket, 2136);
CHECK_OFFSET(Task, storage, 2144);
CHECK_OFFSET(Group, owner, 0);
CHECK_OFFSET(Group, first, 8);
CHECK_OFFSET(Group, last, 16);
CHECK_OFFSET(Group, failures, 24);
CHECK_OFFSET(Group, primary, 32);
CHECK_OFFSET(Group, dispatch, 40);
CHECK_OFFSET(Group, graph, 48);
CHECK_OFFSET(Group, edges, 56);
CHECK_OFFSET(Group, captures, 64);
CHECK_OFFSET(Group, work, 72);
CHECK_OFFSET(Group, argument, 80);
CHECK_OFFSET(Group, outputs, 88);
CHECK_OFFSET(Group, nodes, 96);
CHECK_OFFSET(Group, links, 104);
CHECK_OFFSET(Group, count, 112);
CHECK_OFFSET(Group, ready, 120);
CHECK_OFFSET(Group, tail, 128);
CHECK_OFFSET(Group, admitted, 136);
CHECK_OFFSET(Group, width, 144);
CHECK_OFFSET(Group, next_task, 152);
CHECK_OFFSET(Group, failure_index, 160);
CHECK_OFFSET(Group, error_index, 168);
CHECK_OFFSET(Group, stopping, 176);
CHECK_OFFSET(Group, interrupted, 177);
CHECK_OFFSET(Group, dynamic, 178);
CHECK_OFFSET(Group, generating, 179);
CHECK_OFFSET(Group, serial, 180);
CHECK_OFFSET(Group, idle_contexts, 184);
CHECK_OFFSET(Node, remaining, 0);
CHECK_OFFSET(Node, dependents, 8);
CHECK_OFFSET(Node, next, 16);
CHECK_OFFSET(Node, state, 24);
CHECK_OFFSET(Dependent, destination, 0);
CHECK_OFFSET(Dependent, next, 8);
CHECK_OFFSET(FpnGraphNode, first_edge, 16);
CHECK_OFFSET(FpnGraphNode, name_offset, 8);
CHECK_OFFSET(FpnExecution, arc_link, 32);
CHECK_OFFSET(FpnExecution, cleanup, 2008);
CHECK_OFFSET(FpnExecution, cancelled, 2017);
CHECK_OFFSET(FpnGraphNode, edge_count, 20);
CHECK_OFFSET(FpnGraphEdge, from_node, 4);
#undef CHECK_OFFSET

_Static_assert(sizeof(Group) == 192 && sizeof(Task) == 2144 && sizeof(Node) == 32 && sizeof(Dependent) == 16 &&
               sizeof(FpnGraph) == 8 && sizeof(FpnGraphNode) == 24 &&
               sizeof(FpnGraphEdge) == 8, "Native graph layout");
_Static_assert(NO_NODE == 4294967295u && TASK_QUANTUM == 64, "Native scheduling limits");
_Static_assert(PENDING == 0 && STARTED == 1 && COMPLETE == 2 && FAILED == 3 && BLOCKED == 4,
               "Native scheduling states");

#endif
