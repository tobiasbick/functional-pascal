/* [Documentation](../../../../../docs/pascal/program-structure/runtime/runtime-support.md) */

#ifndef FPAS_PLATFORM_FILES_H
#define FPAS_PLATFORM_FILES_H

#include "host/session.h"

/* Paths are borrowed UTF-8 spans, absolute or relative to the working directory.
   On read success, transfer bytes through buffer for the caller to free. An
   optional cancel stops a pending read. A zero limit permits any size. */
FpasHostReply fpas_file_read(FpasHostBytes path, size_t limit, uint8_t **buffer,
                                 const FpasHostCancel *cancel);
typedef struct FpasFileReader FpasFileReader;

#endif
