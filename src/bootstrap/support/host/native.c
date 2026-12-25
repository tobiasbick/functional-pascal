/* [Documentation](../../../../docs/pascal/program-structure/runtime/runtime-support.md) */

#define _POSIX_C_SOURCE 200809L

#include "codegen/target.h"
#include "host/session.h"

#include <stdlib.h>
#if defined(FPN_TARGET_OS_WINDOWS)
#define WIN32_LEAN_AND_MEAN
#include <windows.h>

_Static_assert(sizeof(SRWLOCK) <= 48 && sizeof(CONDITION_VARIABLE) <= 48 && sizeof(HANDLE) == 8,
               "Win32 synchronization layout for FPAS host workers");

_Static_assert(sizeof(SECURITY_DESCRIPTOR) == 40 && sizeof(SECURITY_ATTRIBUTES) == 24 &&
               offsetof(SECURITY_ATTRIBUTES, lpSecurityDescriptor) == 8 &&
               sizeof(ACL) + offsetof(ACCESS_ALLOWED_ACE, SidStart) == 16 &&
               offsetof(TOKEN_USER, User) == 0 && offsetof(SID_AND_ATTRIBUTES, Sid) == 0,
               "Win32 pipe security layout for FPAS");
_Static_assert(sizeof(INPUT_RECORD) == 20 && offsetof(INPUT_RECORD, Event) == 4 &&
               offsetof(KEY_EVENT_RECORD, uChar) == 10 && offsetof(KEY_EVENT_RECORD, dwControlKeyState) == 12 &&
               offsetof(MOUSE_EVENT_RECORD, dwEventFlags) == 12 && offsetof(CONSOLE_SCREEN_BUFFER_INFO, srWindow) == 10,
               "Win32 console layout for FPAS");
_Static_assert(sizeof(STARTUPINFOEXW) == 112 && offsetof(STARTUPINFOW, dwFlags) == 60 &&
               offsetof(STARTUPINFOW, hStdInput) == 80 && offsetof(STARTUPINFOW, hStdError) == 96 &&
               offsetof(STARTUPINFOEXW, lpAttributeList) == 104 && sizeof(PROCESS_INFORMATION) == 24 &&
               offsetof(PROCESS_INFORMATION, hThread) == 8,
               "Win32 child launch layout for FPAS");
_Static_assert(sizeof(JOBOBJECT_EXTENDED_LIMIT_INFORMATION) == 144 &&
               offsetof(JOBOBJECT_BASIC_LIMIT_INFORMATION, LimitFlags) == 16 &&
               sizeof(JOBOBJECT_BASIC_ACCOUNTING_INFORMATION) == 48 &&
               offsetof(JOBOBJECT_BASIC_ACCOUNTING_INFORMATION, ActiveProcesses) == 40,
               "Win32 child job layout for FPAS");
#elif defined(FPN_TARGET_OS_LINUX) && defined(FPN_TARGET_CRT_GLIBC)
#include <dirent.h>
#include <poll.h>
#include <pthread.h>
#include <signal.h>
#include <spawn.h>
#include <sys/eventfd.h>
#include <sys/inotify.h>
#include <sys/ioctl.h>
#include <sys/stat.h>
#include <sys/un.h>
#include <sys/wait.h>
#include <termios.h>
#include <time.h>

_Static_assert(sizeof(pthread_mutex_t) <= 48 && sizeof(pthread_cond_t) <= 48 &&
               sizeof(pthread_condattr_t) <= 16 && sizeof(pthread_t) == 8 &&
               _Alignof(pthread_mutex_t) <= 8 && _Alignof(pthread_cond_t) <= 8 &&
               _Alignof(pthread_condattr_t) <= 8 && CLOCK_MONOTONIC == 1 &&
               (EFD_CLOEXEC | EFD_NONBLOCK) == 0x80800,
               "Linux synchronization layout for FPAS host workers");
_Static_assert(sizeof(posix_spawnattr_t) <= 352 && sizeof(posix_spawn_file_actions_t) <= 96 &&
               _Alignof(posix_spawnattr_t) <= 8 && _Alignof(posix_spawn_file_actions_t) <= 8 &&
               sizeof(sigset_t) == 128 && sizeof(siginfo_t) == 128 && offsetof(siginfo_t, si_code) == 8 &&
               offsetof(siginfo_t, si_pid) == 16 && offsetof(siginfo_t, si_status) == 24,
               "Linux spawn and wait layout for FPAS children");
_Static_assert((POSIX_SPAWN_SETPGROUP | POSIX_SPAWN_SETSIGDEF | POSIX_SPAWN_SETSIGMASK) == 14 &&
               (WEXITED | WNOHANG | WNOWAIT) == 0x1000005 && P_PID == 1 && CLD_EXITED == 1,
               "Linux spawn and wait flags for FPAS children");

_Static_assert(offsetof(struct dirent, d_name) == 19, "Linux directory entry layout for FPAS files");
_Static_assert(sizeof(struct pollfd) == 8 && offsetof(struct pollfd, events) == 4 &&
               offsetof(struct pollfd, revents) == 6 && sizeof(struct inotify_event) == 16 &&
               offsetof(struct inotify_event, mask) == 4 && offsetof(struct inotify_event, len) == 12,
               "Linux directory watch layout for FPAS files");

_Static_assert(sizeof(struct stat) <= 144 && offsetof(struct stat, st_mode) == 24 &&
               offsetof(struct stat, st_uid) == 28 && offsetof(struct stat, st_gid) == 32 &&
               offsetof(struct stat, st_dev) == 0 && offsetof(struct stat, st_ino) == 8 &&
               offsetof(struct stat, st_nlink) == 16 && offsetof(struct stat, st_size) == 48 &&
               offsetof(struct stat, st_atim) == 72 && offsetof(struct stat, st_mtim) == 88 &&
               offsetof(struct stat, st_ctim) == 104 && offsetof(struct timespec, tv_nsec) == 8,
               "x86-64 Linux stat layout for FPAS files");
_Static_assert(sizeof(struct timespec) == 16 && UTIME_OMIT == 1073741822,
               "x86-64 Linux timestamp layout for FPAS files");
_Static_assert(sizeof(struct sockaddr_un) == 110 && offsetof(struct sockaddr_un, sun_path) == 2,
               "Linux socket address layout for FPAS pipes");
_Static_assert(sizeof(struct termios) == 60 && offsetof(struct termios, c_cflag) == 8 &&
               offsetof(struct termios, c_lflag) == 12 && offsetof(struct termios, c_cc) == 17 &&
               VTIME == 5 && VMIN == 6 && offsetof(struct winsize, ws_col) == 2,
               "Linux terminal layout for FPAS");
#else
#error "Add the native host ABI checks for this target"
#endif

_Static_assert(FPAS_HOST_READ_COUNT == 4 &&
               FPAS_HOST_READ_START == 1 && FPAS_HOST_READ_POLL == 2 &&
               FPAS_HOST_READ_WAIT == 3 && FPAS_HOST_READ_CANCEL == 4,
               "FPAS host worker protocol");
