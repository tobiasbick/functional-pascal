/* [Documentation](../../../../../docs/pascal/program-structure/runtime/runtime-support.md) */

#include "platform/filesystem/files_windows_internal.h"
#include "host/native/response.h"

static HANDLE open_path(FpasHostBytes path, DWORD access, DWORD disposition, DWORD *error)
{
    wchar_t *name = wide_path(path, error);
    if (name == NULL) {
        return INVALID_HANDLE_VALUE;
    }
    HANDLE file = CreateFileW(name, access, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, NULL,
                              disposition, FILE_ATTRIBUTE_NORMAL, NULL);
    *error = file == INVALID_HANDLE_VALUE ? GetLastError() : ERROR_SUCCESS;
    if (*error == ERROR_ACCESS_DENIED) {
        DWORD attributes = GetFileAttributesW(name);
        if (attributes != INVALID_FILE_ATTRIBUTES && (attributes & FILE_ATTRIBUTE_DIRECTORY) != 0) {
            *error = ERROR_DIRECTORY;
        }
    }
    free(name);
    return file;
}

static FpasHostReply read_all(HANDLE file, size_t limit, uint8_t **buffer, const FpasHostCancel *cancel)
{
    uint8_t chunk[FILE_IO_CHUNK];
    FpasResponseBuffer response = {.limit = limit};
    FpasHostReply reply = file_done();
    for (;;) {
        if (file_cancelled(cancel)) {
            reply = io_error(FPAS_IO_OTHER);
            break;
        }
        DWORD count = 0;
        if (!ReadFile(file, chunk, sizeof(chunk), &count, NULL)) {
            reply = windows_error(GetLastError());
            break;
        }
        if (count == 0) {
            *buffer = response.bytes;
            return (FpasHostReply){.value.bytes = {response.bytes, response.length}};
        }
        if (!fpas_response_append(&response, chunk, count)) {
            reply = io_error(FPAS_IO_LIMIT);
            break;
        }
    }
    free(response.bytes);
    return reply;
}

static FpasHostReply regular_file(HANDLE file)
{
    if (GetFileType(file) != FILE_TYPE_DISK) {
        return io_error(FPAS_IO_WRONG_TYPE);
    }
    BY_HANDLE_FILE_INFORMATION info;
    if (!GetFileInformationByHandle(file, &info)) {
        return windows_error(GetLastError());
    }
    return (info.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) != 0 ?
           io_error(FPAS_IO_WRONG_TYPE) : file_done();
}

FpasHostReply fpas_file_read(FpasHostBytes path, size_t limit, uint8_t **buffer,
                                 const FpasHostCancel *cancel)
{
    DWORD error;
    HANDLE file = open_path(path, GENERIC_READ, OPEN_EXISTING, &error);
    if (file == INVALID_HANDLE_VALUE) {
        return windows_error(error);
    }
    FpasHostReply reply = regular_file(file);
    if (reply.status == FPAS_HOST_OK) {
        reply = read_all(file, limit, buffer, cancel);
    }
    (void)CloseHandle(file);
    return reply;
}
