/* [Documentation](../../../../../docs/pascal/program-structure/runtime/runtime-support.md) */

#ifdef __APPLE__
#define _DARWIN_C_SOURCE
#endif
#define _POSIX_C_SOURCE 200809L

#include "platform/filesystem/files_posix_internal.h"
#include "host/native/response.h"

#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>

static int open_read(FpasHostBytes path, int flags)
{
    char *name = copy_path(path);
    if (name == NULL) {
        return -1;
    }
    int file = open(name, O_RDONLY | O_CLOEXEC | O_NOCTTY | O_NONBLOCK | flags);
    int code = errno;
    free(name);
    if (file == -1) {
        errno = code;
    }
    return file;
}

static FpasHostReply regular_file(int file, struct stat *info)
{
    if (fstat(file, info) != 0) {
        return errno_error(errno);
    }
    return S_ISREG(info->st_mode) ? file_done() : io_error(FPAS_IO_WRONG_TYPE);
}

static FpasHostReply read_all(int file, size_t limit, uint8_t **buffer, const FpasHostCancel *cancel)
{
    uint8_t chunk[FILE_IO_CHUNK];
    FpasResponseBuffer response = {.limit = limit};
    FpasHostReply reply = file_done();
    for (;;) {
        if (file_cancelled(cancel)) {
            reply = io_error(FPAS_IO_OTHER);
            break;
        }
        ssize_t count = read(file, chunk, sizeof(chunk));
        if (count < 0 && errno == EINTR) {
            continue;
        }
        if (count < 0) {
            reply = errno_error(errno);
            break;
        }
        if (count == 0) {
            *buffer = response.bytes;
            return (FpasHostReply){.value.bytes = {response.bytes, response.length}};
        }
        if (!fpas_response_append(&response, chunk, (size_t)count)) {
            reply = io_error(FPAS_IO_LIMIT);
            break;
        }
    }
    free(response.bytes);
    return reply;
}

FpasHostReply fpas_file_read(FpasHostBytes path, size_t limit, uint8_t **buffer,
                                 const FpasHostCancel *cancel)
{
    int file = open_read(path, 0);
    if (file == -1) {
        return errno_error(errno);
    }
    struct stat info;
    FpasHostReply reply = regular_file(file, &info);
    if (reply.status == FPAS_HOST_OK) {
        reply = read_all(file, limit, buffer, cancel);
    }
    (void)close(file);
    return reply;
}
