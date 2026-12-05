#include "common.h"
#include "valuation.h"

#include <string.h>

struct Batch {
    size_t bid;
    size_t qty;
    Price cost;
};

size_t batch_bid(const struct Batch *batch) {
    assert(batch != NULL);
    return batch->bid;
}

size_t batch_qty(const struct Batch *batch) {
    assert(batch != NULL);
    return batch->qty;
}

Price batch_cost(const struct Batch *batch) {
    assert(batch != NULL);
    return batch->cost;
}

struct Batch *new_batch(size_t *next_batch_id, size_t qty, Price cost) {
    assert(next_batch_id != NULL);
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