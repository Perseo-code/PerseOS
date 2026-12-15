#include <error/error.h>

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
        }
    }
}