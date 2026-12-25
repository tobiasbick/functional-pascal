/* [Documentation](../../../docs/pascal/program-structure/runtime/native-execution.md#native-host-imports) */

#ifndef FPAS_NATIVE_HOST_BRIDGE_H
#define FPAS_NATIVE_HOST_BRIDGE_H

#include "runtime/heap.h"
#include "support/host/digest.h"
#include "support/host/session.h"

/* Preserve the request, reply, temporary ARC hold, and callbacks for a host call. */
typedef struct {
    FpasHostRequest request;
    FpasHostReply reply;
    FpnFrame root;
    uintptr_t value;
    uint64_t work[36];
} FpnHostCall;

#endif
