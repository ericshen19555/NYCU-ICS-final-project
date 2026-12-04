#pragma once
#include "common.h"

#define container_of(ptr, type, member) \
    ((type *)((char *)(ptr) - offsetof(type, member)))

bool strlcpy_overflow_then_fuck(char *dest, const char *src, size_t n);
