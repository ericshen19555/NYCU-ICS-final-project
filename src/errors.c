#include "common.h"
#include "errors.h"

#include <stdio.h>

bool NULL_then_fuck(const void *ptr, const char *FUCK_msg) {
    if (ptr == NULL) {
        if (FUCK_msg) FUCKING(FUCK_msg);
        return true;
    }
    return false;
}

bool NULL_then_err(const void *ptr, const char *ERR_msg) {
    if (ptr == NULL) {
        if (ERR_msg) ERRING(ERR_msg);
        return true;
    }
    return false;
}
