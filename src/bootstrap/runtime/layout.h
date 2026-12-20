/* [Documentation](../../../docs/pascal/program-structure/native-layout.md) */

#ifndef FPAS_RUNTIME_LAYOUT_H
#define FPAS_RUNTIME_LAYOUT_H

#include "runtime/arc.h"
#include "runtime/tasks.h"
#include "ir/program.h"

#include <stddef.h>

_Static_assert(_Alignof(FpnOwner) <= _Alignof(uintptr_t), "Native owner payload alignment");
_Static_assert(sizeof(FpnTracePoint) == 12 && sizeof(FpnDebugBinding) == 20,
               "x86-64 native debug ABI");

/* Borrowed path and its authority for one checked access. */
typedef struct {
    uintptr_t root;
    const uintptr_t *slots;
    size_t count;
    const Object *authority;
} FpnBorrowPath;

_Static_assert(sizeof(FpnBorrowPath) == 32, "Native borrow path scratch storage");

/* Byte offsets, sizes, and object kind ids shared with Runtime.Layout. */
enum {
    FPN_WORD_SIZE = 8,
    FPN_TASK_STATE_SIZE = 56,
    FPN_FRAME_SIZE = 104,
    FPN_FRAME_PREVIOUS = 0,
    FPN_FRAME_SLOTS = 8,
    FPN_FRAME_REFERENCES = 16,
    FPN_FRAME_OBJECT_START = 2,
    FPN_FRAME_DIRECT = 4,
    FPN_FRAME_COUNT = 24,
    FPN_FRAME_SAFEPOINT = 28,
    FPN_FRAME_OWNERS = 32,
    FPN_FRAME_SCOPED = 40,
    FPN_FRAME_DISCARDED = 48,
    FPN_FRAME_RELEASING = 56,
    FPN_FRAME_RETURNING = 64,
    FPN_FRAME_LAYOUT = 72,
    FPN_FRAME_INSTRUCTION = 80,
    FPN_FRAME_DEBUG_LINE = 84,
    FPN_FRAME_DEBUG_ID = 88,
    FPN_FRAME_DEBUG_FILE = 96,
    FPN_FRAME_LAYOUT_SIZE = 40,
    FPN_FRAME_LAYOUT_COUNT = 0,
    FPN_FRAME_LAYOUT_CAPTURES = 4,
    FPN_FRAME_LAYOUT_PARAMETERS = 8,
    FPN_FRAME_LAYOUT_TRACE_COUNT = 12,
    FPN_FRAME_LAYOUT_NAME = 16,
    FPN_FRAME_LAYOUT_DEBUG_COUNT = 20,
    FPN_FRAME_LAYOUT_SAFEPOINTS = 24,
    FPN_FRAME_LAYOUT_MAPS = 28,
    FPN_FRAME_LAYOUT_CODE = 32,
    FPN_FRAME_LAYOUT_PC_TABLE = 36,
    FPN_OBJECT_STRONG = 56,
    FPN_OBJECT_PENDING = 64,
    FPN_OBJECT_DROPS = 72,
    FPN_OBJECT_HEADER = 80,
    FPN_OBJECT_AUX = 0,
    FPN_OBJECT_BYTES = 8,
    FPN_OBJECT_LENGTH = 16,
    FPN_OBJECT_REFERENCES = 24,
    FPN_OBJECT_ROUTINE = 32,
    FPN_OBJECT_KIND = 40,
    FPN_OBJECT_TAG = 44,
    FPN_OBJECT_NATIVE_CODE = 48,
    FPN_OBJECT_STATE = 52,
    FPN_OBJECT_OWNED = 53,
    FPN_OBJECT_WEAK = 54,
    FPN_OBJECT_EXCLUSIVE = 55,
    FPN_OBJECT_FIELDS = FPN_OBJECT_HEADER,
    FPN_OWNER_SIZE = 56,
    FPN_OWNER_FIELDS = 0,
    FPN_OWNER_OLDER = 8,
    FPN_OWNER_LINK = 16,
    FPN_OWNER_SCOPE_PREVIOUS = 24,
    FPN_OWNER_RELEASE_PARENT = 32,
    FPN_OWNER_SCOPE_SLOT = 40,
    FPN_OWNER_RELEASE_FIELDS = 48,
    FPN_KIND_STRING = 0,
    FPN_KIND_ARRAY = 1,
    FPN_KIND_RECORD = 2,
    FPN_KIND_CLOSURE = 3,
    FPN_KIND_VARIANT = 4,
    FPN_KIND_REFERENCE_ARRAY = 5,
    FPN_KIND_FILE = 6,
    FPN_KIND_DICT = 7,
    FPN_KIND_PLACE = 8,
    FPN_KIND_BORROW = 9,
    FPN_KIND_NUMBER = 10,
    FPN_CANCEL_PARENT = 0,
    FPN_CANCEL_CLEANUP = 8,
    FPN_CANCEL_DRAINING = 16,
    FPN_CANCEL_STOPPING = 24,
    FPN_TYPE_FLOAT32 = 13,
    FPN_TYPE_FLOAT64 = 14,
    FPN_EXECUTION_FRAMES = 0,
    FPN_EXECUTION_PARENT = 8,
    FPN_EXECUTION_BORROWS = 16,
    FPN_EXECUTION_NEXT = 24,
    FPN_EXECUTION_FAILURE_VALUE = 40,
    FPN_EXECUTION_DRAINING = 2016,
    FPN_EXECUTION_CANCELLED = 2017,
    FPN_EXECUTION_FAILED = 2018,
    FPN_FAILURE_SIZE = 1968,
    FPN_FAILURE_CODE = 8,
    FPN_FAILURE_ASSERTION_LAYOUTS = 16,
    FPN_FAILURE_ASSERTION_TYPE = 24,
    FPN_FAILURE_TEXT = 28,
    FPN_FAILURE_TEXT_SIZE = 384,
    FPN_FAILURE_TRACE = 416,
    FPN_FAILURE_TRACE_COUNT = 1952,
    FPN_FAILURE_TRACE_TRUNCATED = 1960,
    FPN_TRACE_FRAME_SIZE = 24,
    FPN_TRACE_FRAME_ROUTINE = 0,
    FPN_TRACE_FRAME_PATH = 8,
    FPN_TRACE_FRAME_LINE = 16,
    FPN_TRACE_POINT_SIZE = 12,
    FPN_TRACE_POINT_INSTRUCTION = 0,
    FPN_TRACE_POINT_LINE = 4,
    FPN_TRACE_POINT_PATH = 8,
    FPN_DEBUG_BINDING_SIZE = 20,
    FPN_DEBUG_BINDING_SLOT = 0,
    FPN_DEBUG_BINDING_FIRST = 4,
    FPN_DEBUG_BINDING_PAST = 8,
    FPN_DEBUG_BINDING_TYPE = 12,
    FPN_DEBUG_BINDING_NAME = 16,
    FPN_ROOT_SPAN_SIZE = 16,
    FPN_ROOT_SPAN_SLOTS = 0,
    FPN_ROOT_SPAN_COUNT = 8,
    FPN_BORROW_PATH_ROOT = 0,
    FPN_BORROW_PATH_SLOTS = 8,
    FPN_BORROW_PATH_COUNT = 16,
    FPN_BORROW_PATH_AUTHORITY = 24
};

/* Word indices in the payload of an active borrow. */
enum { FPN_BORROW_ROOT = 0, FPN_BORROW_AUTHORITY = 1, FPN_BORROW_PREVIOUS = 2,
       FPN_BORROW_OWNER_FRAME = 3, FPN_BORROW_SLOTS = 4 };
enum { FPN_BORROW_ACTIVE_TAG = 1,
       FPN_BORROW_REFERENCES = (1 << FPN_BORROW_AUTHORITY) | (1 << FPN_BORROW_PREVIOUS) };

#define FPN_CHECK(condition) _Static_assert(condition, #condition)

FPN_CHECK(sizeof(uintptr_t) == FPN_WORD_SIZE);
FPN_CHECK(sizeof(FpnFrame) == FPN_FRAME_SIZE);
FPN_CHECK(offsetof(FpnFrame, previous) == FPN_FRAME_PREVIOUS);
FPN_CHECK(offsetof(FpnFrame, slots) == FPN_FRAME_SLOTS);
FPN_CHECK(offsetof(FpnFrame, references) == FPN_FRAME_REFERENCES);
FPN_CHECK(offsetof(FpnFrame, count) == FPN_FRAME_COUNT);
FPN_CHECK(offsetof(FpnFrame, safepoint) == FPN_FRAME_SAFEPOINT);
FPN_CHECK(offsetof(FpnFrame, owners) == FPN_FRAME_OWNERS);
FPN_CHECK(offsetof(FpnFrame, scoped) == FPN_FRAME_SCOPED);
FPN_CHECK(offsetof(FpnFrame, discarded) == FPN_FRAME_DISCARDED);
FPN_CHECK(offsetof(FpnFrame, releasing) == FPN_FRAME_RELEASING);
FPN_CHECK(offsetof(FpnFrame, returning) == FPN_FRAME_RETURNING);
FPN_CHECK(offsetof(FpnFrame, layout) == FPN_FRAME_LAYOUT);
FPN_CHECK(offsetof(FpnFrame, instruction) == FPN_FRAME_INSTRUCTION);
FPN_CHECK(offsetof(FpnFrame, debug_line) == FPN_FRAME_DEBUG_LINE);
FPN_CHECK(offsetof(FpnFrame, debug_id) == FPN_FRAME_DEBUG_ID);
FPN_CHECK(offsetof(FpnFrame, debug_file) == FPN_FRAME_DEBUG_FILE);
FPN_CHECK(sizeof(FpnFrameLayout) == FPN_FRAME_LAYOUT_SIZE);
FPN_CHECK(offsetof(FpnFrameLayout, count) == FPN_FRAME_LAYOUT_COUNT);
FPN_CHECK(offsetof(FpnFrameLayout, captures) == FPN_FRAME_LAYOUT_CAPTURES);
FPN_CHECK(offsetof(FpnFrameLayout, parameters) == FPN_FRAME_LAYOUT_PARAMETERS);
FPN_CHECK(offsetof(FpnFrameLayout, trace_count) == FPN_FRAME_LAYOUT_TRACE_COUNT);
FPN_CHECK(offsetof(FpnFrameLayout, name_offset) == FPN_FRAME_LAYOUT_NAME);
FPN_CHECK(offsetof(FpnFrameLayout, debug_count) == FPN_FRAME_LAYOUT_DEBUG_COUNT);
FPN_CHECK(offsetof(FpnFrameLayout, safepoints) == FPN_FRAME_LAYOUT_SAFEPOINTS);
FPN_CHECK(offsetof(FpnFrameLayout, maps) == FPN_FRAME_LAYOUT_MAPS);
FPN_CHECK(offsetof(FpnFrameLayout, code_offset) == FPN_FRAME_LAYOUT_CODE);
FPN_CHECK(offsetof(FpnFrameLayout, pc_table) == FPN_FRAME_LAYOUT_PC_TABLE);
FPN_CHECK(offsetof(Object, strong) == FPN_OBJECT_STRONG);
FPN_CHECK(offsetof(Object, pending) == FPN_OBJECT_PENDING);
FPN_CHECK(offsetof(Object, drops) == FPN_OBJECT_DROPS);
FPN_CHECK(offsetof(Object, fields) == FPN_OBJECT_HEADER);
FPN_CHECK(offsetof(Object, aux) == FPN_OBJECT_AUX);
FPN_CHECK(offsetof(Object, bytes) == FPN_OBJECT_BYTES);
FPN_CHECK(offsetof(Object, length) == FPN_OBJECT_LENGTH);
FPN_CHECK(offsetof(Object, references) == FPN_OBJECT_REFERENCES);
FPN_CHECK(offsetof(Object, routine) == FPN_OBJECT_ROUTINE);
FPN_CHECK(offsetof(Object, kind) == FPN_OBJECT_KIND);
FPN_CHECK(offsetof(Object, tag) == FPN_OBJECT_TAG);
FPN_CHECK(offsetof(Object, native_code) == FPN_OBJECT_NATIVE_CODE);
FPN_CHECK(offsetof(Object, state) == FPN_OBJECT_STATE);
FPN_CHECK(offsetof(Object, owned) == FPN_OBJECT_OWNED);
FPN_CHECK(offsetof(Object, weak) == FPN_OBJECT_WEAK);
FPN_CHECK(offsetof(Object, exclusive) == FPN_OBJECT_EXCLUSIVE);
FPN_CHECK(offsetof(Object, fields) == FPN_OBJECT_FIELDS);
FPN_CHECK(sizeof(FpnOwner) == FPN_OWNER_SIZE);
FPN_CHECK(offsetof(FpnOwner, fields) == FPN_OWNER_FIELDS);
FPN_CHECK(offsetof(FpnOwner, older) == FPN_OWNER_OLDER);
FPN_CHECK(offsetof(FpnOwner, link) == FPN_OWNER_LINK);
FPN_CHECK(offsetof(FpnOwner, scope_previous) == FPN_OWNER_SCOPE_PREVIOUS);
FPN_CHECK(offsetof(FpnOwner, release_parent) == FPN_OWNER_RELEASE_PARENT);
FPN_CHECK(offsetof(FpnOwner, scope_slot) == FPN_OWNER_SCOPE_SLOT);
FPN_CHECK(offsetof(FpnOwner, release_fields) == FPN_OWNER_RELEASE_FIELDS);
FPN_CHECK((int)FPN_STRING == (int)FPN_KIND_STRING);
FPN_CHECK((int)FPN_ARRAY == (int)FPN_KIND_ARRAY);
FPN_CHECK((int)FPN_RECORD == (int)FPN_KIND_RECORD);
FPN_CHECK((int)FPN_CLOSURE == (int)FPN_KIND_CLOSURE);
FPN_CHECK((int)FPN_VARIANT == (int)FPN_KIND_VARIANT);
FPN_CHECK((int)FPN_REFERENCE_ARRAY == (int)FPN_KIND_REFERENCE_ARRAY);
FPN_CHECK((int)FPN_FILE == (int)FPN_KIND_FILE);
FPN_CHECK((int)FPN_DICT == (int)FPN_KIND_DICT);
FPN_CHECK((int)FPN_PLACE == (int)FPN_KIND_PLACE);
FPN_CHECK((int)FPN_BORROW == (int)FPN_KIND_BORROW);
FPN_CHECK((int)FPN_NUMBER == (int)FPN_KIND_NUMBER);
FPN_CHECK(offsetof(FpnHeapState, objects) == FPN_HEAP_OBJECTS);
FPN_CHECK(offsetof(FpnHeapState, pending) == FPN_HEAP_PENDING);
FPN_CHECK(offsetof(FpnHeapState, live) == FPN_HEAP_LIVE);
FPN_CHECK(offsetof(FpnHeapState, peak) == FPN_HEAP_PEAK);
FPN_CHECK(offsetof(FpnHeapState, acquired) == FPN_HEAP_ACQUIRED);
FPN_CHECK(offsetof(FpnHeapState, released) == FPN_HEAP_RELEASED);
FPN_CHECK(offsetof(FpnHeapState, buckets) == FPN_HEAP_BUCKETS);
FPN_CHECK(offsetof(FpnHeapState, capacity) == FPN_HEAP_CAPACITY);
FPN_CHECK(offsetof(FpnHeapState, indexed) == FPN_HEAP_INDEXED);
FPN_CHECK(offsetof(FpnHeapState, used) == FPN_HEAP_USED);
FPN_CHECK(offsetof(FpnHeapState, threshold) == FPN_HEAP_THRESHOLD);
FPN_CHECK(offsetof(FpnHeapState, commits) == FPN_HEAP_COMMITS);
FPN_CHECK(offsetof(FpnHeapState, root_visits) == FPN_HEAP_ROOT_VISITS);
FPN_CHECK(offsetof(FpnHeapState, stress) == FPN_HEAP_STRESS);
FPN_CHECK(offsetof(FpnHeapState, audit) == FPN_HEAP_AUDIT);
FPN_CHECK(offsetof(FpnHeapState, lookup_cache) == FPN_HEAP_LOOKUP_CACHE);
FPN_CHECK(offsetof(FpnHeapState, candidates) == FPN_HEAP_CANDIDATES);
FPN_CHECK(offsetof(FpnHeapState, limit) == FPN_HEAP_LIMIT);
FPN_CHECK(offsetof(FpnHeapState, root_mode) == FPN_HEAP_ROOT_MODE);
FPN_CHECK(offsetof(FpnHeapState, weak) == FPN_HEAP_WEAK);
FPN_CHECK(offsetof(FpnHeapState, dead) == FPN_HEAP_DEAD);
FPN_CHECK(offsetof(FpnHeapState, recovered) == FPN_HEAP_RECOVERED);
FPN_CHECK(offsetof(FpnHeapState, reused) == FPN_HEAP_REUSED);
FPN_CHECK(offsetof(FpnHeapState, settles) == FPN_HEAP_SETTLES);
FPN_CHECK(offsetof(FpnHeapState, settle_ns) == FPN_HEAP_SETTLE_NS);
FPN_CHECK(sizeof(FpnHeapState) == 8368);
FPN_CHECK(sizeof(FpnExecution) == 2024);
FPN_CHECK(offsetof(FpnExecution, frames) == FPN_EXECUTION_FRAMES);
FPN_CHECK(offsetof(FpnExecution, parent) == FPN_EXECUTION_PARENT);
FPN_CHECK(offsetof(FpnExecution, borrows) == FPN_EXECUTION_BORROWS);
FPN_CHECK(offsetof(FpnExecution, arc_next) == FPN_EXECUTION_NEXT);
FPN_CHECK(offsetof(FpnExecution, failure) + offsetof(FpnFailure, value) == FPN_EXECUTION_FAILURE_VALUE);
FPN_CHECK(offsetof(FpnExecution, draining) == FPN_EXECUTION_DRAINING);
FPN_CHECK(offsetof(FpnExecution, cancelled) == FPN_EXECUTION_CANCELLED);
FPN_CHECK(offsetof(FpnExecution, failed) == FPN_EXECUTION_FAILED);
FPN_CHECK(sizeof(FpnFailure) == FPN_FAILURE_SIZE);
FPN_CHECK(offsetof(FpnFailure, value) == 0);
FPN_CHECK(offsetof(FpnFailure, code) == FPN_FAILURE_CODE);
FPN_CHECK(offsetof(FpnFailure, assertion_layouts) == FPN_FAILURE_ASSERTION_LAYOUTS);
FPN_CHECK(offsetof(FpnFailure, assertion_type) == FPN_FAILURE_ASSERTION_TYPE);
FPN_CHECK(offsetof(FpnFailure, text) == FPN_FAILURE_TEXT);
FPN_CHECK(sizeof(((FpnFailure *)0)->text) == FPN_FAILURE_TEXT_SIZE);
FPN_CHECK(offsetof(FpnFailure, trace) == FPN_FAILURE_TRACE);
FPN_CHECK(offsetof(FpnFailure, trace_count) == FPN_FAILURE_TRACE_COUNT);
FPN_CHECK(offsetof(FpnFailure, trace_truncated) == FPN_FAILURE_TRACE_TRUNCATED);
FPN_CHECK(sizeof(FpnTraceFrame) == FPN_TRACE_FRAME_SIZE);
FPN_CHECK(offsetof(FpnTraceFrame, routine) == FPN_TRACE_FRAME_ROUTINE);
FPN_CHECK(offsetof(FpnTraceFrame, path) == FPN_TRACE_FRAME_PATH);
FPN_CHECK(offsetof(FpnTraceFrame, line) == FPN_TRACE_FRAME_LINE);
FPN_CHECK(sizeof(FpnTracePoint) == FPN_TRACE_POINT_SIZE);
FPN_CHECK(offsetof(FpnTracePoint, instruction) == FPN_TRACE_POINT_INSTRUCTION);
FPN_CHECK(offsetof(FpnTracePoint, line) == FPN_TRACE_POINT_LINE);
FPN_CHECK(offsetof(FpnTracePoint, path_offset) == FPN_TRACE_POINT_PATH);
FPN_CHECK(sizeof(FpnDebugBinding) == FPN_DEBUG_BINDING_SIZE);
FPN_CHECK(offsetof(FpnDebugBinding, slot) == FPN_DEBUG_BINDING_SLOT);
FPN_CHECK(offsetof(FpnDebugBinding, first) == FPN_DEBUG_BINDING_FIRST);
FPN_CHECK(offsetof(FpnDebugBinding, past) == FPN_DEBUG_BINDING_PAST);
FPN_CHECK(offsetof(FpnDebugBinding, type) == FPN_DEBUG_BINDING_TYPE);
FPN_CHECK(offsetof(FpnDebugBinding, name_offset) == FPN_DEBUG_BINDING_NAME);
FPN_CHECK(FPN_TRACE_LIMIT == 64 && FPAS_REPORTED_FAILURE == 5105 && FPAS_REPORTED_ERROR == 5107);
FPN_CHECK(sizeof(FpnRootSpan) == FPN_ROOT_SPAN_SIZE);
FPN_CHECK(offsetof(FpnRootSpan, slots) == FPN_ROOT_SPAN_SLOTS);
FPN_CHECK(offsetof(FpnRootSpan, count) == FPN_ROOT_SPAN_COUNT);
FPN_CHECK(offsetof(FpnCancellation, parent) == FPN_CANCEL_PARENT);
FPN_CHECK(offsetof(FpnCancellation, cleanup) == FPN_CANCEL_CLEANUP);
FPN_CHECK(offsetof(FpnCancellation, draining) == FPN_CANCEL_DRAINING);
FPN_CHECK(offsetof(FpnCancellation, stopping) == FPN_CANCEL_STOPPING);
FPN_CHECK(sizeof(bool) == 1);
FPN_CHECK((int)FPAS_TYPE_FLOAT32 == (int)FPN_TYPE_FLOAT32);
FPN_CHECK((int)FPAS_TYPE_FLOAT64 == (int)FPN_TYPE_FLOAT64);
FPN_CHECK(offsetof(FpnBorrowPath, root) == FPN_BORROW_PATH_ROOT);
FPN_CHECK(offsetof(FpnBorrowPath, slots) == FPN_BORROW_PATH_SLOTS);
FPN_CHECK(offsetof(FpnBorrowPath, count) == FPN_BORROW_PATH_COUNT);
FPN_CHECK(offsetof(FpnBorrowPath, authority) == FPN_BORROW_PATH_AUTHORITY);

#undef FPN_CHECK

#endif
