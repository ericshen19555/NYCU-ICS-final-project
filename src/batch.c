#include "common.h"
#include "valuation.h"

#include <stdlib.h>
#include <string.h>

struct Batch {
    size_t bid;
    size_t qty;
    Money cost;
};

size_t batch_bid(const struct Batch *batch) {
    assert(batch != NULL);
    return batch->bid;
}

size_t batch_qty(const struct Batch *batch) {
    assert(batch != NULL);
    return batch->qty;
}

Money batch_cost(const struct Batch *batch) {
    assert(batch != NULL);
    return batch->cost;
}

struct Batch *new_batch(size_t *next_batch_id, size_t qty, Money cost) {
    assert(next_batch_id != NULL);
    assert(qty != 0);
    struct Batch *batch = malloc(sizeof(struct Batch));
    if (batch == NULL) return NULL;
    size_t bid = *next_batch_id;
    ++(*next_batch_id);
    *batch = (struct Batch){
        .bid  = bid,
        .qty  = qty,
        .cost = cost
    };
    return batch;
}

void free_batch(struct Batch *batch) {
    if (batch == NULL) return;
    free(batch);
}

void free_batch_cb(void *batch) {
    free_batch(*(struct Batch **)batch);
}

Money batch_take_qty(struct Batch *batch, size_t qty) {
    assert(batch != NULL);
    assert(qty != 0);
    assert(qty <= batch->qty);
    batch->qty -= qty;
    return batch_cost(batch) * qty;
}
