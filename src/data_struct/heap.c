#include "heap.h"

#include <stddef.h>
#include <stdint.h>
#include <assert.h>
#include <string.h>

#define BUFSIZE 64

static void *shiftptr(const void *heap, size_t index, size_t elem_size) {
    return (uint8_t *)heap + index * elem_size;
}

static void siftdown_with_buf(void *heap, void *buf, size_t startpos, size_t pos, size_t elem_size, HeapCmpFn cmp) {
    assert(heap != NULL);
    assert(elem_size != 0);
    assert(elem_size <= BUFSIZE);
    assert(cmp != NULL);
    uint8_t *newitem = buf;
    while (pos > startpos) {
        size_t parentpos = (pos - 1) >> 1;
        uint8_t *parent = shiftptr(heap, parentpos, elem_size);
        if (cmp(newitem, parent) < 0) {
            memcpy(shiftptr(heap, pos, elem_size), parent, elem_size);
            pos = parentpos;
            continue;
        }
        break;
    }
    memcpy(shiftptr(heap, pos, elem_size), newitem, elem_size);
}

static void siftdown(void *heap, size_t startpos, size_t pos, size_t elem_size, HeapCmpFn cmp) {
    uint8_t buf[BUFSIZE];
    memcpy(buf, shiftptr(heap, pos, elem_size), elem_size);
    siftdown_with_buf(heap, buf, startpos, pos, elem_size, cmp);
}

static void siftup_with_buf(void *heap, void *buf, size_t pos, size_t endpos, size_t elem_size, HeapCmpFn cmp) {
    assert(heap != NULL);
    assert(elem_size != 0);
    assert(elem_size <= BUFSIZE);
    assert(cmp != NULL);
    size_t startpos = pos;
    uint8_t *newitem = buf;
    size_t childpos = 2*pos + 1;
    while (childpos < endpos) {
        size_t rightpos = childpos + 1;
        void *child = shiftptr(heap, childpos, elem_size);
        void *right = shiftptr(heap, rightpos, elem_size);
        if (rightpos < endpos && cmp(child, right) >= 0) {
            childpos = rightpos;
            child    = right;
        }
        memcpy(shiftptr(heap, pos, elem_size), child, elem_size);
        pos = childpos;
        childpos = 2*pos + 1;
    }
    memcpy(shiftptr(heap, pos, elem_size), newitem, elem_size);
    siftdown_with_buf(heap, buf, startpos, pos, elem_size, cmp);
}

static void siftup(void *heap, size_t pos, size_t endpos, size_t elem_size, HeapCmpFn cmp) {
    uint8_t buf[BUFSIZE];
    memcpy(buf, shiftptr(heap, pos, elem_size), elem_size);
    siftup_with_buf(heap, buf, pos, endpos, elem_size, cmp);
}

void heappush(void *heap, size_t len, size_t elem_size, HeapCmpFn cmp) {
    assert(len != 0);
    siftdown(heap, 0, len - 1, elem_size, cmp);
}

void heappop(void *heap, size_t len, size_t elem_size, HeapCmpFn cmp) {
    assert(heap != NULL);
    assert(elem_size != 0);
    assert(elem_size <= BUFSIZE);
    assert(len != 0);
    --len;
    if (len == 0) return;
    uint8_t *back = shiftptr(heap, len, elem_size);
    heapreplace(heap, len, back, elem_size, cmp);
}

void heapreplace(void *heap, size_t len, void *value, size_t elem_size, HeapCmpFn cmp) {
    assert(heap != NULL);
    assert(value != NULL);
    assert(elem_size != 0);
    assert(elem_size <= BUFSIZE);
    assert(len != 0);
    uint8_t buf[BUFSIZE];
    memcpy(buf, heap, elem_size);
    siftup_with_buf(heap, value, 0, len, elem_size, cmp);
    memcpy(value, buf, elem_size);
}

void heappushpop(void *heap, size_t len, void *value, size_t elem_size, HeapCmpFn cmp) {
    assert(heap != NULL);
    assert(value != NULL);
    assert(elem_size != 0);
    assert(elem_size <= BUFSIZE);
    assert(cmp != NULL);
    if (len && cmp(heap, value) < 0) {
        heapreplace(heap, len, value, elem_size, cmp);
    }
}

void heapify(void *heap, size_t len, size_t elem_size, HeapCmpFn cmp) {
    for (size_t i = len / 2; i != 0; ) {
        --i;
        siftup(heap, i, len, elem_size, cmp);
    }
}
