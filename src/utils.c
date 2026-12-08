#include "common.h"
#include "utils.h"

#include <stdio.h>
#include <string.h>

bool readline(char *buf, size_t size, FILE *fp) {
    assert(buf != NULL);
    assert(fp != NULL);
    if (fgets(buf, size, fp) == NULL) return false;
    buf[strcspn(buf, "\n")] = '\0';  // remove `\n` from idiot `fgets`
    return true;
}

bool no_readline_then_fuck(char *buf, size_t size, FILE *fp) {
    assert(buf != NULL);
    assert(fp != NULL);
    if (!readline(buf, size, fp)) {
        FUCKING(FUCK_READING_LINE);
        return true;
    }
    return false;
}

bool not_eol_then_fuck(char *tok_state) {
    if (tok_state != NULL && strtok_r(NULL, SPACES, &tok_state) != NULL) {
        FUCKING(FUCK_INPUT_ARGUMENT);
        return true;
    }
    return false;
}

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

size_t strlcpy(char *dest, const char *src, size_t size) {
    size_t src_len = strlen(src);
    if (size > 0) {
        size_t copy_len = (src_len >= size) ? (size - 1) : src_len;
        memcpy(dest, src, copy_len);
        dest[copy_len] = '\0';
    }
    return src_len;
}

char *strtok_r(char *str, const char *delim, char **saveptr) {
    if (str == NULL) str = *saveptr;
    str += strspn(str, delim);
    if (*str == '\0') {
        *saveptr = str;
        return NULL;  // end of string
    }
    char *tok = str;
    str = tok + strcspn(tok, delim);
    if (*str == '\0') {
        *saveptr = str;
    } else {
        *str = '\0';
        *saveptr = str + 1;
    }
    return tok;
}
