#include "common.h"
#include "utils.h"

#include <string.h>

bool strlcpy_overflow_then_fuck(char *dest, const char *src, size_t n) {
    assert(dest != NULL);
    assert(src != NULL);
    size_t src_len = strlcpy(dest, src, n);
    if (src_len >= n) {
        FUCKING(FUCK_TOO_LONG);
        return true;
    }
    return false;
}
