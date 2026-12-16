#include <error/error.h>
#include <stdbool.h>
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
}