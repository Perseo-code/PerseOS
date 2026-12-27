#pragma once
#include <drivers/vga/vga.h>
#include <memory.h>
#include <stdbool.h>
#define ISAWARNING(var) \
    print(var ? "<WARNING:>" : "<ERR:>")
#define RAISE(type, specific, warning, str) \
    raise(create_err(type, specific, warning, str))

typedef enum AllErrTypes {
    GENERICERR,
    FSERR,
    SHELLERR,
    DEVICEERR,
    MEMERR
} AllErrTypes;

typedef enum {
    ERR_INVALID_ARGS,
    ERR_OUT_OF_MEMORY,
    GENERIC_END
} ErrGeneric;



typedef enum {
    /* Filesystem */
    ERR_NOT_FOUND,
    ERR_ALREADY_EXISTS,
    ERR_PARENT_NOT_FOUND,
    ERR_COULD_NOT_OPEN,
    /* Node type */
    ERR_NOT_A_FILE,
    ERR_NOT_A_FOLDER,

    /* Directory */
    ERR_DIRECTORY_NOT_EMPTY,
    ERR_DIRECTORY_BUSY,
    ERR_CANNOT_REMOVE_ROOT,
    ERR_CANNOT_RENAME_ROOT,

    /* File */
    ERR_FILE_EMPTY,
    ERR_READ_FAILED,
    ERR_WRITE_FAILED,

    /* Copy / Move */
    ERR_SOURCE_NOT_FOUND,
    ERR_DESTINATION_EXISTS,
    ERR_SAME_SOURCE_DESTINATION,
    ERR_COPY_INTO_SELF,
    ERR_MOVE_INTO_SELF,

    // Resolve Err
    ERR_RESOLVE,
    FS_END
} FSErr;

typedef enum
{
    /* Shell */
    ERR_UNKNOWN_COMMAND,
    ERR_INVALID_SYNTAX,
    ERR_MISSING_QUOTE,
    ERR_TOO_MANY_ARGS,
    ERR_COMMAND_TOO_LONG,
    SHELL_END
} ShellErr;



typedef enum {
    /* Devices */
    ERR_DEVICE_NOT_FOUND,
    ERR_DEVICE_BUSY,
    ERR_DEVICE_READ_FAILED,
    ERR_DEVICE_WRITE_FAILED,

    /* ATA */
    ERR_DRIVE_NOT_FOUND,
    ERR_SECTOR_OUT_OF_RANGE,
    ERR_DISK_FULL,
    ERR_TIMEOUT,
    DEVICE_END
} DeviceErr;



typedef enum {
    ERR_NULLPTR,
    ERR_INVALID_PARAMS_VMM,
    MEM_END
} MemoryErr;


typedef struct Error {
    AllErrTypes type;
    uint8_t err;
    bool warning;
    char* args;
} Error;

Error* create_err(AllErrTypes type, uint8_t err, bool warning, const char* args);

void raise(Error*);

void panic(const char* msg);