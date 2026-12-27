#include <error/error.h>
#include <stdbool.h>

const char* GenericMsg[GENERIC_END] = {
    "Invalid Args",
    "Out of Memory"
};

const char* FSMsg[FS_END] = {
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

const char* ShellMsg[SHELL_END] = {
    "Unknown Command",
    "Invalid Syntax",
    "Missing Quote",
    "Too many arguments",
    "Command is too long"
};

const char* DeviceMsg[DEVICE_END] = {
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

const char* MemoryMsg[MEM_END] = {
    "Null pointer",
    "Couldn't create virtual address: Invalid Parameters"
};


Error* create_err(AllErrTypes type, uint8_t err, bool warning, const char* args) {
    Error* result = kmalloc(sizeof(Error));
    result->type = type;
    result->err = err;
    result->warning = warning;
    if (args != NULL) {
        result->args = kmalloc(strlen(args) + 1);
        strcpy(result->args, args);
    } else {
        result->args = NULL;
    }

    return result;
}

void raise(Error* err) {
    char* msg;
    bool is_null = err->args == NULL;
    if (!is_null) {
        msg = err->args;
    }

    print(err->warning ? "<Warning:>" : "<ERR:>");
    if (is_null) {
        switch (err->type) {
            case GENERICERR:
                msg = GenericMsg[err->err];
                break;
            case FSERR:
                msg = FSMsg[err->err];
                break;
            case SHELLERR:
                msg = ShellMsg[err->err];
                break;
            case DEVICEERR:
                msg = DeviceMsg[err->err];
                break;
            case MEMERR:
                msg = MemoryMsg[err->err];
                break;
        }
    }
    println(msg);
}


void panic(const char* msg) {
    println(msg);
    println("KERNEL PANIC");
    asm volatile ("cli; hlt");
}