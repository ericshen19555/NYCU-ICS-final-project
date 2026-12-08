#pragma once
#include "common.h"

#define container_of(ptr, type, member) \
    ((type *)((char *)(ptr) - offsetof(type, member)))
#define SPACES " \t\n\v\f\r"

bool readline(char *buf, size_t size, FILE *fp);
bool no_readline_then_fuck(char *buf, size_t size, FILE *fp);
bool not_eol_then_fuck(char *tok_state);
bool strlcpy_overflow_then_fuck(char *dest, const char *src, size_t n);

size_t strlcpy(char *dest, const char *src, size_t size);
char *strtok_r(char *str, const char *delim, char **saveptr);
