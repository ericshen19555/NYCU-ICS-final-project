#include "fail_alloc.h"

#include <stdlib.h>

void *__real_malloc(size_t size);
void *__real_calloc(size_t count, size_t size);
void *__real_realloc(void *ptr, size_t size);

static size_t remaining;
static int armed;

void fail_alloc_after(size_t allocation_number) {
    remaining = allocation_number;
    armed = 1;
}

void fail_alloc_disable(void) {
    armed = 0;
}

static int should_fail(void) {
    if (!armed) return 0;
    if (--remaining != 0) return 0;
    armed = 0;
    return 1;
}

void *__wrap_malloc(size_t size) {
    return should_fail() ? NULL : __real_malloc(size);
}

void *__wrap_calloc(size_t count, size_t size) {
    return should_fail() ? NULL : __real_calloc(count, size);
}

void *__wrap_realloc(void *ptr, size_t size) {
    return should_fail() ? NULL : __real_realloc(ptr, size);
}
