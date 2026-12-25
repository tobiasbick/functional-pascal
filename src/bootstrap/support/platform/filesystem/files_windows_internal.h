/* [Documentation](../../../../../docs/pascal/program-structure/runtime/runtime-support.md) */

#ifndef FPAS_PLATFORM_FILES_WINDOWS_INTERNAL_H
#define FPAS_PLATFORM_FILES_WINDOWS_INTERNAL_H

#include "platform/filesystem/files_internal.h"
#include "platform/text/windows_text.h"

#include <limits.h>
#include <windows.h>
#include <winternl.h>

_Static_assert(offsetof(FILE_RENAME_INFO, FileNameLength) == 16 && offsetof(FILE_RENAME_INFO, FileName) == 20 &&
               sizeof(FILE_RENAME_INFO) == 24 && FileDispositionInfoEx == 21 && sizeof(FILE_DISPOSITION_INFO) == 1,
               "Windows rename and disposition layout for FPAS files");
_Static_assert(sizeof(OVERLAPPED) == 32 && offsetof(OVERLAPPED, hEvent) == 24 &&
               offsetof(FILE_NOTIFY_INFORMATION, FileName) == 12, "Windows lock and watch layout for FPAS files");
_Static_assert(sizeof(WIN32_FIND_DATAW) == 592 && offsetof(WIN32_FIND_DATAW, cFileName) == 44 &&
               offsetof(WIN32_FIND_DATAW, dwReserved0) == 36 && offsetof(FILE_ID_BOTH_DIR_INFO, FileName) == 104 &&
               offsetof(FILE_ID_BOTH_DIR_INFO, FileNameLength) == 60, "Windows directory entry layout for FPAS files");
_Static_assert(sizeof(UNICODE_STRING) == 16 && offsetof(UNICODE_STRING, Buffer) == 8 &&
               sizeof(OBJECT_ATTRIBUTES) == 48 && offsetof(OBJECT_ATTRIBUTES, Attributes) == 24 &&
               sizeof(IO_STATUS_BLOCK) == 16, "Windows relative file layout for FPAS files");
_Static_assert(sizeof(FILE_BASIC_INFO) == 40 && offsetof(FILE_BASIC_INFO, FileAttributes) == 32 &&
               sizeof(FILE_STANDARD_INFO) == 24 && offsetof(FILE_STANDARD_INFO, EndOfFile) == 8 &&
               offsetof(FILE_STANDARD_INFO, NumberOfLinks) == 16 && sizeof(FILE_ATTRIBUTE_TAG_INFO) == 8 &&
               sizeof(FILE_ID_INFO) == 24 && offsetof(FILE_ID_INFO, FileId) == 8 &&
               offsetof(BY_HANDLE_FILE_INFORMATION, dwVolumeSerialNumber) == 28 &&
               offsetof(BY_HANDLE_FILE_INFORMATION, nFileIndexHigh) == 44 &&
               offsetof(BY_HANDLE_FILE_INFORMATION, nFileIndexLow) == 48,
               "Windows file metadata layout for FPAS files");

/* Convert Windows error code to the guest I/O error family. */
static inline FpasHostReply classify_windows_error(DWORD code)
{
    switch (code) {
    case ERROR_FILE_NOT_FOUND:
    case ERROR_PATH_NOT_FOUND:
    case ERROR_BAD_NETPATH:
        return io_error(FPAS_IO_NOT_FOUND);
    case ERROR_INVALID_NAME:
    case ERROR_BAD_PATHNAME:
    case ERROR_FILENAME_EXCED_RANGE:
    case ERROR_INVALID_PARAMETER:
        return io_error(FPAS_IO_INVALID_PATH);
    case ERROR_FILE_EXISTS:
    case ERROR_ALREADY_EXISTS:
        return io_error(FPAS_IO_ALREADY_EXISTS);
    case ERROR_DIR_NOT_EMPTY:
        return io_error(FPAS_IO_NOT_EMPTY);
    case ERROR_DIRECTORY:
        return io_error(FPAS_IO_WRONG_TYPE);
    case ERROR_NOT_SAME_DEVICE:
        return io_error(FPAS_IO_CROSS_DEVICE);
    case ERROR_ACCESS_DENIED:
    case ERROR_PRIVILEGE_NOT_HELD:
    case ERROR_WRITE_PROTECT:
        return io_error(FPAS_IO_ACCESS_DENIED);
    case ERROR_SHARING_VIOLATION:
    case ERROR_LOCK_VIOLATION:
        return io_error(FPAS_IO_BUSY);
    case ERROR_DISK_FULL:
    case ERROR_HANDLE_DISK_FULL:
    case ERROR_DISK_QUOTA_EXCEEDED:
        return io_error(FPAS_IO_DISK_FULL);
    case ERROR_NOT_ENOUGH_MEMORY:
    case ERROR_OUTOFMEMORY:
    case ERROR_TOO_MANY_OPEN_FILES:
        return io_error(FPAS_IO_LIMIT);
    default:
        return io_error(FPAS_IO_OTHER);
    }
}

static inline FpasHostReply windows_error(DWORD code)
{
    FpasHostReply reply = classify_windows_error(code);
    reply.native_code = code;
    return reply;
}

/* Copy path into owned UTF-16. Set error and return NULL for invalid input or
   allocation failure. The caller frees the copy. */
static inline wchar_t *wide_path(FpasHostBytes path, DWORD *error)
{
    if (path.data == NULL) {
        *error = ERROR_INVALID_NAME;
        return NULL;
    }
    wchar_t *name = fpas_win_wide_text(path);
    if (name == NULL) {
        bool valid = path.length != 0 && path.length <= INT_MAX && memchr(path.data, 0, path.length) == NULL &&
                     fpas_valid_utf8(path.data, path.length);
        *error = valid ? ERROR_NOT_ENOUGH_MEMORY : ERROR_INVALID_NAME;
    }
    return name;
}

#endif
