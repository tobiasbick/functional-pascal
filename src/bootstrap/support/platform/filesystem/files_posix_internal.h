/* [Documentation](../../../../../docs/pascal/program-structure/runtime/runtime-support.md) */

#ifndef FPAS_PLATFORM_FILES_POSIX_INTERNAL_H
#define FPAS_PLATFORM_FILES_POSIX_INTERNAL_H

#include "platform/filesystem/files_internal.h"

#include <errno.h>
#include <sys/stat.h>

/* Convert POSIX error code to the guest I/O error family. */
static inline FpasHostReply classify_errno(int code)
{
    switch (code) {
    case ENOENT:
        return io_error(FPAS_IO_NOT_FOUND);
    case ENOTDIR:
    case EISDIR:
    case ELOOP:
        return io_error(FPAS_IO_WRONG_TYPE);
    case ENAMETOOLONG:
    case EINVAL:
        return io_error(FPAS_IO_INVALID_PATH);
    case EEXIST:
        return io_error(FPAS_IO_ALREADY_EXISTS);
    case ENOTEMPTY:
        return io_error(FPAS_IO_NOT_EMPTY);
    case EXDEV:
        return io_error(FPAS_IO_CROSS_DEVICE);
    case EACCES:
    case EPERM:
    case EROFS:
        return io_error(FPAS_IO_ACCESS_DENIED);
    case EBUSY:
    case ETXTBSY:
        return io_error(FPAS_IO_BUSY);
    case ENOSPC:
#ifdef EDQUOT
    case EDQUOT:
#endif
        return io_error(FPAS_IO_DISK_FULL);
    case EFBIG:
    case ENOMEM:
    case EMFILE:
    case ENFILE:
        return io_error(FPAS_IO_LIMIT);
    default:
        return io_error(FPAS_IO_OTHER);
    }
}

static inline FpasHostReply errno_error(int code)
{
    FpasHostReply reply = classify_errno(code);
    reply.native_code = (uint32_t)code;
    return reply;
}

/* Copy path to an owned NUL-terminated string. Return NULL and set errno
   when the path is invalid or allocation fails. The caller frees the copy. */
static inline char *copy_path(FpasHostBytes path)
{
    if (path.length == SIZE_MAX) {
        errno = ENAMETOOLONG;
        return NULL;
    }
    if (path.data == NULL || path.length == 0 || memchr(path.data, 0, path.length) != NULL) {
        errno = EINVAL;
        return NULL;
    }
    char *copy = malloc(path.length + 1);
    if (copy != NULL) {
        memcpy(copy, path.data, path.length);
        copy[path.length] = '\0';
    }
    return copy;
}

#endif
