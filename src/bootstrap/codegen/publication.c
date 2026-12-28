/* [Documentation](../../../docs/pascal/program-structure/compiler/native-compiler.md) */

#ifndef _WIN32
#define _POSIX_C_SOURCE 200809L
#endif

#include "codegen/buffer.h"

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include "platform/text/windows_text.h"
#else
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#endif
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

bool fpn_write_executable(const char *path, const FpnBuffer *buffer)
{
#ifdef _WIN32
    wchar_t *target = fpas_win_wide_text((FpasHostBytes){(const uint8_t *)path, strlen(path)});
    if (target == NULL) {
        fputs("fpas-native: cannot convert output path\n", stderr);
        return false;
    }
    size_t target_len = wcslen(target);
    if (target_len > SIZE_MAX / sizeof(wchar_t) - 48) {
        free(target);
        fputs("fpas-native: output path too long\n", stderr);
        return false;
    }
    wchar_t *staged = malloc((target_len + 48) * sizeof(*staged));
    if (staged == NULL) {
        free(target);
        fputs("fpas-native: cannot allocate output path\n", stderr);
        return false;
    }
    HANDLE file = INVALID_HANDLE_VALUE;
    DWORD pid = GetCurrentProcessId();
    for (unsigned attempt = 0; attempt < 256 && file == INVALID_HANDLE_VALUE; ++attempt) {
        swprintf(staged, target_len + 48, L"%ls.fpas-native-%lu-%u", target, (unsigned long)pid, attempt);
        file = CreateFileW(staged, GENERIC_WRITE, 0, NULL, CREATE_NEW, FILE_ATTRIBUTE_NORMAL, NULL);
    }
    if (file == INVALID_HANDLE_VALUE) {
        free(staged);
        free(target);
        fputs("fpas-native: cannot create output\n", stderr);
        return false;
    }
    size_t offset = 0;
    bool written = true;
    while (offset < buffer->length) {
        DWORD chunk = buffer->length - offset > UINT32_MAX ? UINT32_MAX : (DWORD)(buffer->length - offset);
        DWORD count = 0;
        if (!WriteFile(file, buffer->data + offset, chunk, &count, NULL) || count == 0) {
            written = false;
            break;
        }
        offset += count;
    }
    bool closed = CloseHandle(file) != 0;
    bool published = false;
    if (!written || !closed) {
        fputs("fpas-native: incomplete executable output\n", stderr);
        DeleteFileW(staged);
    } else if (!MoveFileExW(staged, target, 0)) {
        fputs("fpas-native: cannot publish executable\n", stderr);
        DeleteFileW(staged);
    } else {
        published = true;
    }
    free(staged);
    free(target);
    return published;
#else
    const char suffix[] = ".fpas-native-XXXXXX";
    size_t length = strlen(path);
    char *staged = length > SIZE_MAX - sizeof(suffix) ? NULL : malloc(length + sizeof(suffix));
    if (staged == NULL) {
        fputs("fpas-native: cannot allocate output path\n", stderr);
        return false;
    }
    memcpy(staged, path, length);
    memcpy(staged + length, suffix, sizeof(suffix));
    int file = mkstemp(staged);
    if (file < 0) {
        perror("fpas-native: cannot create output");
        free(staged);
        return false;
    }
    size_t offset = 0;
    while (offset < buffer->length) {
        ssize_t count = write(file, buffer->data + offset, buffer->length - offset);
        if (count > 0) {
            offset += (size_t)count;
        } else if (count == 0 || errno != EINTR) {
            break;
        }
    }
    bool written = offset == buffer->length && fchmod(file, 0755) == 0;
    bool closed = close(file) == 0;
    bool published = false;
    if (!written || !closed) {
        fputs("fpas-native: incomplete executable output\n", stderr);
    } else if (link(staged, path) != 0) {
        perror("fpas-native: cannot publish executable");
    } else {
        published = true;
    }
    if (unlink(staged) != 0) {
        perror("fpas-native: cannot remove staged output");
        published = false;
    }
    free(staged);
    return published;
#endif
}
