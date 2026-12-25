/* [Documentation](../../../../../docs/pascal/program-structure/runtime/runtime-support.md) */

#ifndef FPAS_PLATFORM_FILES_INTERNAL_H
#define FPAS_PLATFORM_FILES_INTERNAL_H

#include "platform/filesystem/files.h"
#include "text/utf8.h"

#include <stdlib.h>
#include <string.h>

enum { FILE_IO_CHUNK = 65536 };

/* Construct a host reply carrying guest I/O error. */
static inline FpasHostReply io_error(FpasIoError error)
{
    return (FpasHostReply){.status = FPAS_HOST_IO_ERROR, .error = error};
}

/* Return the success reply for Boolean filesystem operations. */
static inline FpasHostReply file_done(void)
{
    return (FpasHostReply){.value.stopped = true};
}

/* Query the optional cancellation callback for this operation. */
static inline bool file_cancelled(const FpasHostCancel *cancel)
{
    return cancel != NULL && cancel->requested(cancel->context);
}

#endif
