#pragma once
#include <drivers/vga/vga.h>
#include <memory.h>
#define ISAWARNING(var) \
    print(var ? "<WARNING:>" : "<ERR:>")
#define RAISE(type, specific, warning, str) \
    raise(create_err(type, specific, warning, str))

#ifdef __cplusplus
extern "C" {
#endif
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

inline const char* GenericMsg[GENERIC_END] = {
    "Invalid Args",
    "Out of Memory"
};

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

inline const char* FSMsg[FS_END] = {
    "Not Found",
    "Already Exists",
    "Parent not found",
    "Could not open file",
    "Not a file",
    "Not a folder",
    "Directory not empty",
    "Directory Busy",
    "Cannot Remove Root",
    "Cannot Rename Root",
    "File Empty",
    "Read failed",
    "Write failed",
    "Source not found",
    "Destination Exists",
    "Same source destination",
    "Copy into self",
    "Move into self",
    "Error when resolving the path",
};

typedef enum
{
    /* Shell */
    ERR_UNKNOWN_COMMAND,
    ERR_INVALID_SYNTAX,
    ERR_MISSING_QUOTE,
    SHELL_END
} ShellErr;

inline const char* ShellMsg[SHELL_END] = {
    "Unknown Command",
    "Invalid Syntax",
    "Missing Quote"
};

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

inline const char* DeviceMsg[DEVICE_END] = {
    "Device Not Found",
    "Device Busy",
    "Device Read Failed",
    "Device Write Failed",
    // ATA (For the future)
    "ATA Drive not found",
    "Sector out of range",
    "Full disk",
    "Timeout"
};

typedef enum {
    ERR_NULLPTR,
    ERR_INVALID_PARAMS_VMM,
    MEM_END
} MemoryErr;

inline const char* MemoryMsg[MEM_END] = {
    "Null pointer",
    "Couldn't create virtual address: Invalid Parameters"
};

typedef struct Error {
    AllErrTypes type;
    uint8_t err;
    bool warning;
    char* args;
} Error;

Error* create_err(AllErrTypes type, uint8_t err, bool warning, const char* args);

void raise(Error*);

#ifdef __cplusplus
}
#endif