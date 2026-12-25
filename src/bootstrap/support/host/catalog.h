/* [Documentation](../../../../docs/pascal/program-structure/runtime/runtime-support.md) */

#ifndef FPAS_HOST_CATALOG_H
#define FPAS_HOST_CATALOG_H

#include "program.h"

/* Indices for the built-in host operation catalog. */
typedef enum {
    FPAS_HOST_UNKNOWN, /* Unrecognized operation or unused asynchronous slot. */
    FPAS_HOST_CONSOLE_WRITE, /* Write UTF-8 text to a console stream. */
    FPAS_HOST_FS_READ, /* Read file bytes. */
    FPAS_HOST_FS_WRITE, /* Write, create, append, or atomically replace a file. */
    FPAS_HOST_FS_COPY, /* Copy file contents or access permissions. */
    FPAS_HOST_FS_MOVE, /* Move a file. */
    FPAS_HOST_FS_FILE_DELETE, /* Unlink a file or symbolic link. */
    FPAS_HOST_FS_STAT, /* Inspect an entry or its resolved target. */
    FPAS_HOST_FS_DIR_CREATE, /* Create a directory and optionally its missing parents. */
    FPAS_HOST_FS_LIST, /* Read the immediate names in a directory. */
    FPAS_HOST_FS_DIR_DELETE, /* Remove a directory, optionally recursively. */
    FPAS_HOST_PROCESS_START, /* Start a child process with explicit launch settings. */
    FPAS_HOST_PROCESS_NEXT, /* Wait for a single child event. */
    FPAS_HOST_PROCESS_CLOCK, /* Read the monotonic process clock. */
    FPAS_HOST_PROCESS_WRITE_STDIN, /* Write a bounded chunk to child stdin. */
    FPAS_HOST_PROCESS_CLOSE_STDIN, /* Close child stdin. */
    FPAS_HOST_PROCESS_REQUEST_STOP, /* Request cooperative child shutdown. */
    FPAS_HOST_PROCESS_STOP, /* Terminate a process tree. */
    FPAS_HOST_PROCESS_RELEASE, /* Consume a process token and close the tree. */
    FPAS_HOST_FS_OPEN_UNDER, /* Acquire a file relative to an open directory. */
    FPAS_HOST_FS_OPEN_READ, /* Acquire a regular file reader. */
    FPAS_HOST_FS_READ_CHUNK, /* Read a bounded block from a file reader. */
    FPAS_HOST_FS_FILE_CONTROL, /* Query, seek, resize or synchronize an open file. */
    FPAS_HOST_FS_HANDLE_WRITE, /* Write a bounded block through an open file. */
    FPAS_HOST_FS_ROOT_STAT, /* Describe an entry relative to a directory. */
    FPAS_HOST_FS_ROOT_LIST, /* List names relative to a directory. */
    FPAS_HOST_FS_ROOT_CHANGE, /* Create, unlink or rename relative to a directory. */
    FPAS_HOST_FS_READ_RELEASE, /* Consume a file reader token and close the file. */
    FPAS_HOST_FS_TEMP_CREATE, /* Acquire a temporary file or directory. */
    FPAS_HOST_FS_TEMP_PATH, /* Read the path of an owned temporary entry. */
    FPAS_HOST_FS_TEMP_RELEASE, /* Consume a temporary entry and delete it. */
    FPAS_HOST_FS_DIR_OPEN, /* Acquire a directory cursor. */
    FPAS_HOST_FS_DIR_NEXT, /* Read one typed directory entry. */
    FPAS_HOST_FS_DIR_RELEASE, /* Close a directory cursor. */
    FPAS_HOST_FS_READ_LINK, /* Read the stored target of a symbolic link. */
    FPAS_HOST_FS_CREATE_LINK, /* Create a symbolic or hard link at an unused name. */
    FPAS_HOST_FS_RESOLVE_PATH, /* Form an absolute path or resolve it through the filesystem. */
    FPAS_HOST_FS_TRY_LOCK, /* Acquire an exclusive lock on a dedicated file. */
    FPAS_HOST_FS_LOCK_RELEASE, /* Release the lock and close the file. */
    FPAS_HOST_FS_SET_METADATA, /* Change one filesystem timestamp or attribute. */
    FPAS_HOST_WATCH_OPEN, /* Start monitoring a directory for changes. */
    FPAS_HOST_WATCH_WAIT, /* Wait for an invalidation of the directory contents. */
    FPAS_HOST_WATCH_RELEASE, /* Stop monitoring and close the watch. */
    FPAS_HOST_PIPE_LISTEN, /* Publish a local byte pipe endpoint. */
    FPAS_HOST_PIPE_CONNECT, /* Connect to a local byte pipe endpoint. */
    FPAS_HOST_PIPE_ACCEPT, /* Accept a stream from a reusable listener. */
    FPAS_HOST_PIPE_READ, /* Read bounded bytes from a pipe, or EOF. */
    FPAS_HOST_PIPE_WRITE, /* Send a bounded prefix of bytes to a pipe. */
    FPAS_HOST_PIPE_CLOSE_WRITE, /* Deliver EOF while retaining the read direction. */
    FPAS_HOST_PIPE_RELEASE, /* Close a pipe and its listening endpoint. */
    FPAS_HOST_IO_ERROR_CODE, /* Read the native code from a guest I/O error. */
    FPAS_HOST_TERMINAL_INFO, /* Inspect the standard output and error terminals. */
    FPAS_HOST_CONSOLE_OPEN, /* Acquire an interactive console session. */
    FPAS_HOST_CONSOLE_SIZE, /* Read the current visible terminal size. */
    FPAS_HOST_CONSOLE_READ, /* Wait for a console event. */
    FPAS_HOST_CONSOLE_RELEASE, /* Restore the terminal and release its session. */
    FPAS_HOST_PROCESS_ENV, /* Read one UTF-8 environment variable of the current process. */
    FPAS_HOST_PROCESS_WALL_CLOCK, /* Read current wall-clock Unix epoch nanoseconds. */
    FPAS_HOST_FS_DIGEST, /* Stream a regular file into a SHA-256 digest. */
    FPAS_HOST_BYTES_DIGEST, /* Hash an in-memory byte array. */
    FPAS_HOST_PROCESS_CLOCK_NS, /* Read a monotonic timestamp in nanoseconds. */
    FPAS_HOST_SIGNAL_SUBSCRIBE, /* Own the pending termination notification. */
    FPAS_HOST_SIGNAL_WAIT, /* Wait for the first termination notification. */
    FPAS_HOST_SIGNAL_RELEASE, /* Return unobserved termination to the runtime. */
    FPAS_HOST_PROCESS_START_TERMINAL, /* Launch a child in a pseudoterminal. */
    FPAS_HOST_PROCESS_RESIZE_TERMINAL, /* Resize a child's pseudoterminal. */
    FPAS_HOST_PROCESS_START_REDIRECTED, /* Launch a child with borrowed streams. */
    FPAS_HOST_PROCESS_WINDOWS_TIME_ZONE, /* Read the Windows system zone offsets at a timestamp. */
    FPAS_HOST_CRYPTO_RANDOM, /* Get secure bytes from the operating system. */
    FPAS_HOST_TCP_LISTEN,
    FPAS_HOST_TCP_CONNECT,
    FPAS_HOST_TCP_ACCEPT,
    FPAS_HOST_TCP_READ,
    FPAS_HOST_TCP_WRITE,
    FPAS_HOST_TCP_SHUTDOWN,
    FPAS_HOST_TCP_PORT,
    FPAS_HOST_TCP_RELEASE_LISTENER,
    FPAS_HOST_TCP_RELEASE_STREAM,
    FPAS_HOST_UDP_BIND,
    FPAS_HOST_UDP_PORT,
    FPAS_HOST_UDP_SEND,
    FPAS_HOST_UDP_RECEIVE,
    FPAS_HOST_UDP_RELEASE,
    FPAS_HOST_DNS_RESOLVE,
    FPAS_HOST_TLS_CONNECT,
    FPAS_HOST_TLS_READ,
    FPAS_HOST_TLS_WRITE,
    FPAS_HOST_TLS_RELEASE,
    FPAS_HOST_PROCESS_DETACHED,
    FPAS_HOST_STREAM_PAIR,
    FPAS_HOST_STREAM_END,
    FPAS_HOST_STREAM_CLOSE,
    FPAS_HOST_TLS_UPGRADE,
    FPAS_HOST_TCP_SHARE,
    FPAS_HOST_UDP_SHARE,
    FPAS_HOST_TCP_SHARED_READ,
    FPAS_HOST_TCP_SHARED_WRITE,
    FPAS_HOST_TCP_SHARED_SHUTDOWN,
    FPAS_HOST_UDP_SHARED_SEND,
    FPAS_HOST_UDP_SHARED_RECEIVE,
    FPAS_HOST_TLS_SHARE,
    FPAS_HOST_TLS_SHARED_READ,
    FPAS_HOST_TLS_SHARED_WRITE,
    FPAS_HOST_FS_SHARE,
    FPAS_HOST_FS_READ_AT,
    FPAS_HOST_FS_WRITE_AT,
    FPAS_HOST_PIPE_SHARE,
    FPAS_HOST_PIPE_SHARED_READ,
    FPAS_HOST_PIPE_SHARED_WRITE,
    FPAS_HOST_PIPE_SHARED_CLOSE,
    FPAS_HOST_STREAM_SHARE,
    FPAS_HOST_STREAM_READ,
    FPAS_HOST_STREAM_WRITE,
    FPAS_HOST_STREAM_SHARED_CLOSE,
    FPAS_HOST_PROCESS_SHARE,
    FPAS_HOST_PROCESS_SHARED_WRITE,
    FPAS_HOST_PROCESS_SHARED_CLOSE,
    FPAS_HOST_PROCESS_OUTPUT,
    FPAS_HOST_CONSOLE_SHARE,
    FPAS_HOST_CONSOLE_SHARED_SIZE,
    FPAS_HOST_TCP_SHARE_LISTENER,
    FPAS_HOST_TCP_SHARED_ACCEPT,
    FPAS_HOST_TLS_ACCEPT,
    FPAS_HOST_DIGEST_STEP,
    FPAS_HOST_OPERATION_COUNT /* Exclusive upper bound for catalog indices. */
} FpasHostOperation;

/* API version accepted by the host catalog verifier. */
enum { FPAS_HOST_API_VERSION = 1 };

/* Test whether operation may run as a bounded read in a parallel graph. */
bool fpas_host_parallel_read(FpasHostOperation operation);
/* Test whether operation dispatches to the filesystem adapter. */
bool fpas_host_filesystem(FpasHostOperation operation);
/* Test whether operation uses the local pipe adapter. */
bool fpas_host_pipe(FpasHostOperation operation);
/* Test whether operation accepts the asynchronous process protocol. */
bool fpas_host_process_async(FpasHostOperation operation);
/* Test whether operation starts a child and returns a native handle. */
bool fpas_host_process_start(FpasHostOperation operation);
/* Return the release operation for a host-resource import, or UNKNOWN. */
FpasHostOperation fpas_host_resource_release(FpasHostOperation operation);
/* Test whether an import acquires a host resource. */
bool fpas_host_acquire(FpasHostOperation operation);
/* An acquisition that takes an existing resource as its first argument. */
bool fpas_host_acquire_from_resource(FpasHostOperation operation);
/* Return true for an operation invoked only by owner cleanup. */
bool fpas_host_release(FpasHostOperation operation);
/* Resolve import by index in program, returning UNKNOWN for an unrecognized import. */
FpasHostOperation fpas_host_import_operation(const FpasProgram *program, size_t import);
/* Verify the names, versions, and signatures of program imports. Return an OK
   diagnostic or the first catalog mismatch. */
FpasDiagnostic fpas_verify_host_catalog(const FpasProgram *program);

#endif
