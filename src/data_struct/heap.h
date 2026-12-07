#pragma once
#include <stddef.h>

typedef int (*HeapCmpFn)(const void *a, const void *b);

void heappush(void *heap, size_t len, size_t elem_size, HeapCmpFn cmp);
void heappop(void *heap, size_t len, size_t elem_size, HeapCmpFn cmp);
void heapreplace(void *heap, size_t len, void *value, size_t elem_size, HeapCmpFn cmp);
void heappushpop(void *heap, size_t len, void *value, size_t elem_size, HeapCmpFn cmp);
void heapify(void *heap, size_t len, size_t elem_size, HeapCmpFn cmp);
