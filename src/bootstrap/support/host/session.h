/* [Documentation](../../../../docs/pascal/program-structure/runtime/runtime-support.md) */

#ifndef FPAS_HOST_SESSION_H
#define FPAS_HOST_SESSION_H

#include "host/catalog.h"

/* Default maximum captured console bytes across both streams. */
#define FPAS_DEFAULT_OUTPUT_LIMIT ((size_t)1024 * 1024)
/* Maximum bytes collected per process stream in one callback. */
#define FPAS_HOST_POLL_CHUNK ((size_t)64 * 1024)
/* Maximum bytes in one process stdin request. */
#define FPAS_HOST_STDIN_CHUNK ((size_t)4096)
/* Maximum bytes in one file or pipe byte chunk. */
#define FPAS_HOST_BYTE_CHUNK ((size_t)64 * 1024)
/* Number of reusable asynchronous job slots. */
#define FPAS_HOST_READ_COUNT 4

/* Non-owning span of bytes. Its owner determines the lifetime. */
typedef struct {
    const uint8_t *data; /* First byte, or NULL for an empty span. */
    size_t length;       /* Number of accessible bytes. */
} FpasHostBytes;

/* Optional cooperative cancellation check borrowed for an operation. */
typedef struct {
    void *context; /* Borrowed callback context. */
    bool (*requested)(void *context); /* Return whether cancellation was requested. */
} FpasHostCancel;

/* Request state or failure reported by the runtime or an adapter. */
typedef enum {
    FPAS_HOST_OK, /* Operation completed successfully. */
    FPAS_HOST_IO_ERROR, /* Recoverable failure with an I/O error tag. */
    FPAS_HOST_UNAVAILABLE, /* Operation has no supporting adapter. */
    FPAS_HOST_LIMIT, /* The host session limit was reached. */
    FPAS_HOST_INVALID, /* Request or adapter reply violated the ABI. */
    FPAS_HOST_PENDING /* An asynchronous poll has no result yet. */
} FpasHostStatus;

/* Synchronous call or asynchronous operation on a job slot. */
typedef enum {
    FPAS_HOST_CALL, /* Execute an operation synchronously. */
    FPAS_HOST_READ_START, /* Start a job in a free slot. */
    FPAS_HOST_READ_POLL, /* Poll and collect one slot. */
    FPAS_HOST_READ_WAIT, /* Wait for any outstanding job to complete. */
    FPAS_HOST_READ_CANCEL /* Cancel and release one slot. */
} FpasHostAction;

/* Guest-visible I/O error tags in catalog order. */
typedef enum {
    FPAS_IO_NOT_FOUND, /* The requested entry does not exist. */
    FPAS_IO_ACCESS_DENIED, /* The host refused access. */
    FPAS_IO_LIMIT, /* A host size or resource limit was reached. */
    FPAS_IO_TIMEOUT, /* The operation exceeded its deadline. */
    FPAS_IO_OTHER, /* Other host I/O failure. */
    FPAS_IO_ALREADY_EXISTS, /* The operation requires a new destination. */
    FPAS_IO_NOT_EMPTY, /* The directory must be empty. */
    FPAS_IO_WRONG_TYPE, /* The entry has an incompatible filesystem type. */
    FPAS_IO_CROSS_DEVICE, /* The requested move crosses filesystem devices. */
    FPAS_IO_INVALID_PATH, /* The path is malformed or unsupported. */
    FPAS_IO_INVALID_TEXT, /* The text is invalid for the operation. */
    FPAS_IO_BUSY, /* Another handle or process prevents the operation. */
    FPAS_IO_DISK_FULL /* The filesystem has no space available to the caller. */
} FpasIoError;

/* Event tags produced by one process-next request. */
typedef enum {
    FPAS_PROCESS_NO_EVENT, /* No event is ready or the sequence is exhausted. */
    FPAS_PROCESS_STDOUT, /* A chunk of stdout bytes. */
    FPAS_PROCESS_STDERR, /* A chunk of stderr bytes. */
    FPAS_PROCESS_EXITED, /* Exit code or negative POSIX signal number. */
    FPAS_PROCESS_OUTPUT_CLOSED /* EOF reached on both stdout and stderr. */
} FpasProcessEvent;

/* File handle modes. The high bit selects whether to follow a final link. */
enum {
    FPAS_FILE_OPEN_READ, FPAS_FILE_OPEN_UPDATE, FPAS_FILE_OPEN_NEW,
    FPAS_FILE_OPEN_TRUNCATE, FPAS_FILE_OPEN_APPEND, FPAS_FILE_OPEN_ROOT,
    FPAS_FILE_OPEN_STDIN, FPAS_FILE_OPEN_FOLLOW = 8,
    FPAS_FILE_OPEN_STDOUT = 16, FPAS_FILE_OPEN_STDERR
};

/* Standard input modes for a new child process. */
enum { FPAS_STDIN_EOF, FPAS_STDIN_PIPE, FPAS_STDIN_INHERIT };

/* Metadata and cursor operations on one open file. */
enum { FPAS_ROOT_CREATE, FPAS_ROOT_DELETE_FILE, FPAS_ROOT_DELETE_DIR, FPAS_ROOT_MOVE };
enum { FPAS_FILE_SIZE, FPAS_FILE_POSITION, FPAS_FILE_SEEK, FPAS_FILE_RESIZE, FPAS_FILE_SYNC };

/* Fields selected by fs.set_metadata. */
enum {
    FPAS_METADATA_ACCESSED, FPAS_METADATA_MODIFIED, FPAS_METADATA_READ_ONLY,
    FPAS_METADATA_EXECUTABLE, FPAS_METADATA_HIDDEN
};

/* Write modes accepted by fs.write. */
typedef enum {
    FPAS_FILE_WRITE_TRUNCATE = 0, /* Create or truncate an existing file. */
    FPAS_FILE_WRITE_CREATE = 1, /* Create a new file and fail if it exists. */
    FPAS_FILE_WRITE_APPEND = 2, /* Create or append bytes to a file. */
    FPAS_FILE_WRITE_REPLACE = 3, /* Atomically replace an existing regular file. */
    FPAS_FILE_WRITE_CREATE_DURABLE = 4, /* Synchronize and publish a new file. */
    FPAS_FILE_WRITE_REPLACE_DURABLE = 5 /* Synchronize and atomically replace an existing file. */
} FpasFileWriteMode;

typedef enum {
    FPAS_MOVE_FILE = 0, /* Rename a file to an unused name. */
    FPAS_MOVE_REPLACE = 1, /* Rename a file over an existing name. */
    FPAS_MOVE_DIRECTORY = 2 /* Rename a directory to an unused name. */
} FpasMoveMode;

typedef enum {
    FPAS_LINK_SYMBOLIC_FILE = 0, /* Symbolic link to a file. */
    FPAS_LINK_SYMBOLIC_DIRECTORY = 1, /* Symbolic link to a directory. */
    FPAS_LINK_HARD = 2 /* Another name for an existing regular file. */
} FpasLinkMode;

/* Portable attribute bits and timestamp order in the metadata reply. */
enum {
    FPAS_FILE_READ_ONLY = 1,
    FPAS_FILE_HIDDEN = 2,
    FPAS_FILE_EXECUTABLE_KNOWN = 4,
    FPAS_FILE_EXECUTABLE = 8,
    FPAS_FILE_DIRECTORY_LINK = 16
};
enum {
    FPAS_FILE_MODIFIED, FPAS_FILE_ACCESSED, FPAS_FILE_CHANGED, FPAS_FILE_CREATED, FPAS_FILE_TIME_COUNT
};

typedef struct {
    int64_t seconds; /* Whole seconds since the Unix epoch. */
    uint32_t nanoseconds; /* Fractional part in the range 0 through 999999999. */
    bool present; /* The filesystem reports this timestamp. */
} FpasFileTime;

typedef struct {
    uint64_t kind, size; /* Entry kind tag and regular file byte size. */
    uint64_t attributes; /* Portable attribute bits. */
    bool identified; /* Volume and ID fields are available. */
    uint64_t volume, id_low, id_high; /* Opaque file identity. */
    uint64_t links; /* Hard link count, or zero if unavailable. */
    FpasFileTime times[FPAS_FILE_TIME_COUNT]; /* Optional filesystem timestamps. */
} FpasFileStat;

/* Operation and borrowed input spans. The selected operation and action
   determine which fields apply. Unused fields are zero. */
typedef struct {
    FpasHostOperation operation; /* Import operation being requested. */
    FpasHostBytes text; /* Path, command name, or console text. */
    FpasHostBytes body; /* Bytes to write or bundle. */
    const FpasHostBytes *arguments; /* Ordered process arguments. */
    size_t argument_count; /* Number of entries in arguments. */
    FpasHostBytes working_directory; /* Nonempty launch directory or an empty span to inherit. */
    const FpasHostBytes *environment; /* Environment assignments and removals. */
    size_t environment_count; /* Number of entries in environment. */
    bool inherit_environment; /* Start with a copy of the parent environment. */
    uint64_t stdin_mode; /* One of the FPAS_STDIN_* modes. */
    uint64_t handle; /* Asynchronous slot or synchronous resource token or handle. */
    uint64_t resource; /* Resource token or native handle on an asynchronous start request. */
    uint64_t read_count; /* Maximum bytes to return from a file or pipe reader. */
    uint64_t offset; /* Absolute byte position, length, or metadata value. */
    uint64_t value; /* Additional scalar input for metadata. */
    uint64_t timeout_ms; /* Requested process wait time in milliseconds. */
    bool stderr_stream; /* Send console text to stderr when true. */
    FpasHostAction action; /* Callback protocol action. */
    FpasHostBytes destination; /* Second path for a copy, move or link. */
    uint64_t write_mode; /* Mode selector for writing, moving or creating a link. */
    bool flag; /* Replacement, recursion, or follow-link flag for the selected operation. */
    /* Maximum bytes for a whole-file read. Zero permits an unbounded read. */
    size_t response_limit;
} FpasHostRequest;

/* Host result whose operation determines the active payload on OK. */
typedef struct {
    FpasHostStatus status; /* Whether the operation returned data, is pending, or failed. */
    FpasIoError error; /* Error tag when status is IO_ERROR. */
    uint32_t native_code; /* Original OS error number when available, or zero. */
    union {
        FpasHostBytes bytes; /* Borrowed file bytes or packed directory names. */
        uint64_t written; /* Byte count, file size, or process clock milliseconds. */
        uint64_t resource; /* Adapter handle on callback, resource token to the program. */
        /* Process next gives an event tag and its exit code or borrowed bytes. */
        struct { FpasProcessEvent kind; int64_t code; FpasHostBytes bytes; } event;
        bool stopped; /* Boolean payload of a filesystem or process operation. */
        FpasFileStat stat; /* Entry metadata. */
    } value; /* Result payload when status is OK. */
} FpasHostReply;

#endif
