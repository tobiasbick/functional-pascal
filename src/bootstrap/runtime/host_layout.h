/* [Documentation](../../../docs/pascal/program-structure/runtime/native-execution.md#native-host-imports) */

#ifndef FPAS_NATIVE_HOST_LAYOUT_H
#define FPAS_NATIVE_HOST_LAYOUT_H

#include "runtime/host.h"

/* Match the host fields in Runtime.Layout, including the x86-64 ABI padding. */
#define CHECK_OFFSET(type, field, offset) _Static_assert(offsetof(type, field) == offset, #type "." #field)
CHECK_OFFSET(FpasHostRequest, text, 8);
CHECK_OFFSET(FpasHostRequest, body, 24);
CHECK_OFFSET(FpasHostRequest, arguments, 40);
CHECK_OFFSET(FpasHostRequest, argument_count, 48);
CHECK_OFFSET(FpasHostRequest, working_directory, 56);
CHECK_OFFSET(FpasHostRequest, environment, 72);
CHECK_OFFSET(FpasHostRequest, environment_count, 80);
CHECK_OFFSET(FpasHostRequest, inherit_environment, 88);
CHECK_OFFSET(FpasHostRequest, stdin_mode, 96);
CHECK_OFFSET(FpasHostRequest, handle, 104);
CHECK_OFFSET(FpasHostRequest, resource, 112);
CHECK_OFFSET(FpasHostRequest, read_count, 120);
CHECK_OFFSET(FpasHostRequest, offset, 128);
CHECK_OFFSET(FpasHostRequest, value, 136);
CHECK_OFFSET(FpasHostRequest, timeout_ms, 144);
CHECK_OFFSET(FpasHostRequest, stderr_stream, 152);
CHECK_OFFSET(FpasHostRequest, destination, 160);
CHECK_OFFSET(FpasHostRequest, write_mode, 176);
CHECK_OFFSET(FpasHostRequest, flag, 184);
CHECK_OFFSET(FpasHostRequest, response_limit, 192);
CHECK_OFFSET(FpnHostCall, reply, 200);
CHECK_OFFSET(FpnHostCall, root, 344);
CHECK_OFFSET(FpnHostCall, value, 448);
CHECK_OFFSET(FpnHostCall, work, 456);
CHECK_OFFSET(FpasHostReply, error, 4);
CHECK_OFFSET(FpasHostReply, native_code, 8);
CHECK_OFFSET(FpasHostReply, value, 16);
CHECK_OFFSET(FpasHostBytes, length, 8);
CHECK_OFFSET(FpasFileStat, identified, 24);
CHECK_OFFSET(FpasFileStat, times, 64);
CHECK_OFFSET(FpasFileTime, nanoseconds, 8);
CHECK_OFFSET(FpasFileTime, present, 12);
CHECK_OFFSET(FpasHostReply, value.event.code, 24);
CHECK_OFFSET(FpasHostReply, value.event.bytes, 32);
#undef CHECK_OFFSET

_Static_assert(sizeof(FpasFileTime) == 16 && sizeof(FpasHostBytes) == 16 && FPAS_FILE_TIME_COUNT == 4,
               "Native host span and timestamp layout");
_Static_assert(sizeof(FpasHostReply) == 144 && sizeof(FpnHostCall) == 744,
               "Native host call scratch storage");
_Static_assert(sizeof(((FpasHostReply *)0)->value) >= 16 + FPAS_DIGEST_SIZE,
               "Inline digest storage follows the result span");
_Static_assert(FPAS_HOST_OK == 0 && FPAS_HOST_IO_ERROR == 1 && FPAS_HOST_PENDING == 5 &&
               FPAS_HOST_BYTE_CHUNK == 65536 && FPAS_HOST_STDIN_CHUNK == 4096, "Native host protocol");
_Static_assert(
    FPAS_HOST_UNKNOWN == 0 &&
    FPAS_HOST_CONSOLE_WRITE == 1 &&
    FPAS_HOST_FS_READ == 2 &&
    FPAS_HOST_FS_WRITE == 3 &&
    FPAS_HOST_FS_COPY == 4 &&
    FPAS_HOST_FS_MOVE == 5 &&
    FPAS_HOST_FS_FILE_DELETE == 6 &&
    FPAS_HOST_FS_STAT == 7 &&
    FPAS_HOST_FS_DIR_CREATE == 8 &&
    FPAS_HOST_FS_LIST == 9 &&
    FPAS_HOST_FS_DIR_DELETE == 10 &&
    FPAS_HOST_PROCESS_START == 11 &&
    FPAS_HOST_PROCESS_NEXT == 12 &&
    FPAS_HOST_PROCESS_CLOCK == 13 &&
    FPAS_HOST_PROCESS_WRITE_STDIN == 14 &&
    FPAS_HOST_PROCESS_CLOSE_STDIN == 15 &&
    FPAS_HOST_PROCESS_REQUEST_STOP == 16 &&
    FPAS_HOST_PROCESS_STOP == 17 &&
    FPAS_HOST_PROCESS_RELEASE == 18 &&
    FPAS_HOST_FS_OPEN_UNDER == 19 &&
    FPAS_HOST_FS_OPEN_READ == 20 &&
    FPAS_HOST_FS_READ_CHUNK == 21 &&
    FPAS_HOST_FS_FILE_CONTROL == 22 &&
    FPAS_HOST_FS_HANDLE_WRITE == 23 &&
    FPAS_HOST_FS_ROOT_STAT == 24 &&
    FPAS_HOST_FS_ROOT_LIST == 25 &&
    FPAS_HOST_FS_ROOT_CHANGE == 26 &&
    FPAS_HOST_FS_READ_RELEASE == 27 &&
    FPAS_HOST_FS_TEMP_CREATE == 28 &&
    FPAS_HOST_FS_TEMP_PATH == 29 &&
    FPAS_HOST_FS_TEMP_RELEASE == 30 &&
    FPAS_HOST_FS_DIR_OPEN == 31 &&
    FPAS_HOST_FS_DIR_NEXT == 32 &&
    FPAS_HOST_FS_DIR_RELEASE == 33 &&
    FPAS_HOST_FS_READ_LINK == 34 &&
    FPAS_HOST_FS_CREATE_LINK == 35 &&
    FPAS_HOST_FS_RESOLVE_PATH == 36 &&
    FPAS_HOST_FS_TRY_LOCK == 37 &&
    FPAS_HOST_FS_LOCK_RELEASE == 38 &&
    FPAS_HOST_FS_SET_METADATA == 39 &&
    FPAS_HOST_WATCH_OPEN == 40 &&
    FPAS_HOST_WATCH_WAIT == 41 &&
    FPAS_HOST_WATCH_RELEASE == 42 &&
    FPAS_HOST_PIPE_LISTEN == 43 &&
    FPAS_HOST_PIPE_CONNECT == 44 &&
    FPAS_HOST_PIPE_ACCEPT == 45 &&
    FPAS_HOST_PIPE_READ == 46 &&
    FPAS_HOST_PIPE_WRITE == 47 &&
    FPAS_HOST_PIPE_CLOSE_WRITE == 48 &&
    FPAS_HOST_PIPE_RELEASE == 49 &&
    FPAS_HOST_IO_ERROR_CODE == 50 &&
    FPAS_HOST_TERMINAL_INFO == 51 &&
    FPAS_HOST_CONSOLE_OPEN == 52 &&
    FPAS_HOST_CONSOLE_SIZE == 53 &&
    FPAS_HOST_CONSOLE_READ == 54 &&
    FPAS_HOST_CONSOLE_RELEASE == 55 &&
    FPAS_HOST_PROCESS_ENV == 56 &&
    FPAS_HOST_PROCESS_WALL_CLOCK == 57 &&
    FPAS_HOST_FS_DIGEST == 58 &&
    FPAS_HOST_BYTES_DIGEST == 59 &&
    FPAS_HOST_PROCESS_CLOCK_NS == 60 &&
    FPAS_HOST_SIGNAL_SUBSCRIBE == 61 &&
    FPAS_HOST_SIGNAL_WAIT == 62 &&
    FPAS_HOST_SIGNAL_RELEASE == 63 &&
    FPAS_HOST_PROCESS_START_TERMINAL == 64 &&
    FPAS_HOST_PROCESS_RESIZE_TERMINAL == 65 &&
    FPAS_HOST_PROCESS_START_REDIRECTED == 66 &&
    FPAS_HOST_PROCESS_WINDOWS_TIME_ZONE == 67 &&
    FPAS_HOST_CRYPTO_RANDOM == 68 &&
    FPAS_HOST_TCP_LISTEN == 69 &&
    FPAS_HOST_TCP_CONNECT == 70 &&
    FPAS_HOST_TCP_ACCEPT == 71 &&
    FPAS_HOST_TCP_READ == 72 &&
    FPAS_HOST_TCP_WRITE == 73 &&
    FPAS_HOST_TCP_SHUTDOWN == 74 &&
    FPAS_HOST_TCP_PORT == 75 &&
    FPAS_HOST_TCP_RELEASE_LISTENER == 76 &&
    FPAS_HOST_TCP_RELEASE_STREAM == 77 &&
    FPAS_HOST_UDP_BIND == 78 &&
    FPAS_HOST_UDP_PORT == 79 &&
    FPAS_HOST_UDP_SEND == 80 &&
    FPAS_HOST_UDP_RECEIVE == 81 &&
    FPAS_HOST_UDP_RELEASE == 82 &&
    FPAS_HOST_DNS_RESOLVE == 83 &&
    FPAS_HOST_TLS_CONNECT == 84 &&
    FPAS_HOST_TLS_READ == 85 &&
    FPAS_HOST_TLS_WRITE == 86 &&
    FPAS_HOST_TLS_RELEASE == 87 &&
    FPAS_HOST_PROCESS_DETACHED == 88 && FPAS_HOST_STREAM_PAIR == 89 &&
    FPAS_HOST_STREAM_END == 90 && FPAS_HOST_STREAM_CLOSE == 91 &&
    FPAS_HOST_TLS_UPGRADE == 92 &&
    FPAS_HOST_TCP_SHARE == 93 &&
    FPAS_HOST_UDP_SHARE == 94 &&
    FPAS_HOST_TCP_SHARED_READ == 95 &&
    FPAS_HOST_TCP_SHARED_WRITE == 96 &&
    FPAS_HOST_TCP_SHARED_SHUTDOWN == 97 &&
    FPAS_HOST_UDP_SHARED_SEND == 98 &&
    FPAS_HOST_UDP_SHARED_RECEIVE == 99 &&
    FPAS_HOST_TLS_SHARE == 100 &&
    FPAS_HOST_TLS_SHARED_READ == 101 &&
    FPAS_HOST_TLS_SHARED_WRITE == 102 &&
    FPAS_HOST_FS_SHARE == 103 &&
    FPAS_HOST_FS_READ_AT == 104 &&
    FPAS_HOST_FS_WRITE_AT == 105 &&
    FPAS_HOST_PIPE_SHARE == 106 &&
    FPAS_HOST_PIPE_SHARED_READ == 107 &&
    FPAS_HOST_PIPE_SHARED_WRITE == 108 &&
    FPAS_HOST_PIPE_SHARED_CLOSE == 109 &&
    FPAS_HOST_STREAM_SHARE == 110 &&
    FPAS_HOST_STREAM_READ == 111 &&
    FPAS_HOST_STREAM_WRITE == 112 &&
    FPAS_HOST_STREAM_SHARED_CLOSE == 113 &&
    FPAS_HOST_PROCESS_SHARE == 114 &&
    FPAS_HOST_PROCESS_SHARED_WRITE == 115 &&
    FPAS_HOST_PROCESS_SHARED_CLOSE == 116 &&
    FPAS_HOST_PROCESS_OUTPUT == 117 &&
    FPAS_HOST_CONSOLE_SHARE == 118 &&
    FPAS_HOST_CONSOLE_SHARED_SIZE == 119 &&
    FPAS_HOST_TCP_SHARE_LISTENER == 120 &&
    FPAS_HOST_TCP_SHARED_ACCEPT == 121 &&
    FPAS_HOST_TLS_ACCEPT == 122 &&
    FPAS_HOST_DIGEST_STEP == 123 &&
    FPAS_HOST_OPERATION_COUNT == 124, "Native host operation indices");

#endif
